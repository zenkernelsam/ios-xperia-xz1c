#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Convert ScannerPro .mlmodelc (espresso JSON+weights) to TFLite.

Usage: espresso2tflite.py <model_dir> <out.tflite>
Handles: convolution (incl. depthwise), activation(6=relu6-chain,3=sigmoid),
elementwise(op0=add, op25=add-const inside relu6 chain), upsample(nearest),
transpose (final NCHW->NHWC handled implicitly by TFLite layout).
"""
import json, struct, sys, os
import numpy as np


def load_blobs(wpath):
    d = open(wpath, 'rb').read()
    n = struct.unpack('<q', d[:8])[0]
    off = 8
    sizes = []
    for i in range(n):
        a, b = struct.unpack('<qq', d[off:off + 16]); off += 16
        sizes.append(b)
    base = off
    blobs = []
    cur = base
    for s in sizes:
        blobs.append(d[cur:cur + s])
        cur += s
    assert cur == len(d), (cur, len(d))
    return blobs


def blob_f16(blob):  # fp16 -> f32
    return np.frombuffer(blob, dtype=np.float16).astype(np.float32)


def blob_f32(blob):
    return np.frombuffer(blob, dtype=np.float32)


def convert(model_dir, out_path):
    import tensorflow as tf
    net = json.load(open(os.path.join(model_dir, 'model.espresso.net')))
    shape = json.load(open(os.path.join(model_dir, 'model.espresso.shape')))
    blobs = load_blobs(os.path.join(model_dir, 'model.espresso.weights'))

    layers = net['layers']
    # input = blob used as bottom but never produced as top
    all_tops = {l['top'] for l in layers}
    all_bottoms = set()
    for l in layers:
        for b in str(l.get('bottom', '')).split(','):
            all_bottoms.add(b.strip())
    candidates = [b for b in all_bottoms if b and b not in all_tops]
    in_name = candidates[0] if candidates else 'input_2'
    inp_shape = None
    if isinstance(shape, dict):
        ls = shape.get('layer_shapes', shape)
        v = ls.get(in_name)
        if isinstance(v, dict):
            inp_shape = (v.get('n', 1), v.get('k', 3), v.get('h', 192), v.get('w', 192))
        else:
            for k, v in ls.items():
                if isinstance(v, dict) and v.get('k') == 3:
                    inp_shape = (v.get('n', 1), v['k'], v.get('h', 192), v.get('w', 192))
                    in_name = k
                    break
    if inp_shape is None:
        inp_shape = (1, 3, 192, 192)
    n, c, h, w = inp_shape
    print('input', in_name, 'NCHW', inp_shape)

    # top-name -> keras tensor
    ts = {}
    inp = tf.keras.Input(shape=(h, w, c), name='espresso_input')  # Keras NHWC
    ts[in_name] = inp
    # alias raw input name variants
    ts['input'] = inp

    skip_tops = set()
    relu6 = tf.keras.layers.ReLU(max_value=6.0)

    def get_bottom(l):
        b = l.get('bottom')
        names = [s.strip() for s in b.split(',')] if isinstance(b, str) else list(b)
        return names

    # pass 1: mark relu6 chain layers (neg/threshold) to fold
    for l in layers:
        if l['type'] == 'elementwise' and l.get('operation') == 25 and 'relu6' in l.get('debug_info', ''):
            skip_tops.add(l['top'])
        if l['type'] == 'activation' and 'relu6_neg' in l.get('debug_info', ''):
            skip_tops.add(l['top'])

    pending = list(layers)
    made = 0
    while pending:
        for l in list(pending):
            tops = l['top']
            if tops in ts:
                pending.remove(l); continue
            bottoms = get_bottom(l)
            bt = [ts.get(b) for b in bottoms]
            t = l['type']
            if t == 'convolution':
                if bt[0] is None: continue
                C = l['C']; K = l['K']; kx = l.get('Nx') or K; ky = l.get('Ny') or K
                g = l.get('n_groups') or 1; sx = l.get('stride_x') or 1; sy = l.get('stride_y') or 1
                pl, pr = l.get('pad_l') or 0, l.get('pad_r') or 0
                pt, pb = l.get('pad_t') or 0, l.get('pad_b') or 0
                wkey = 'blob_weights_f16' if l.get('blob_weights_f16') is not None else 'blob_weights'
                wi = l.get(wkey); bi = l.get('blob_biases')
                wb = blobs[wi]
                wts = blob_f16(wb) if wkey == 'blob_weights_f16' else blob_f32(wb)
                if bi is not None and l.get('has_biases', 1) and len(blobs[bi]) >= C * 2:
                    bb = blobs[bi]
                    bias = blob_f32(bb) if len(bb) == C * 4 else blob_f16(bb)
                else:
                    bias = np.zeros(C, np.float32)
                x = bt[0]
                if pl or pr or pt or pb:
                    x = tf.keras.layers.ZeroPadding2D(((pt, pb), (pl, pr)))(x)
                pad = 'valid' if (pl or pr or pt or pb) else 'same' if (sx == 1 and sy == 1) else 'same'
                if g > 1 and g == C:
                    # depthwise: weights [C,1,ky,kx] -> Keras (ky,kx,1,C)
                    wk = wts.reshape(C, ky, kx).transpose(1, 2, 0).reshape(ky, kx, C, 1)
                    layer = tf.keras.layers.DepthwiseConv2D((ky, kx), strides=(sy, sx), padding=pad,
                                                          depth_multiplier=1, use_bias=True)
                    out = layer(x)
                    layer.set_weights([wk, bias])
                else:
                    inC = len(wts) // (C * ky * kx)
                    wk = wts.reshape(C, inC, ky, kx).transpose(2, 3, 1, 0)  # -> HWIO
                    layer = tf.keras.layers.Conv2D(C, (ky, kx), strides=(sy, sx), padding=pad, use_bias=True)
                    out = layer(x)
                    layer.set_weights([wk, bias])
                if l.get('fused_relu') and not str(l['top']).endswith('relu6_relu__'):
                    out = tf.keras.layers.ReLU()(out)
                ts[l['top']] = out
                pending.remove(l); made += 1
            elif t == 'activation':
                if bt[0] is None: continue
                mode = l.get('mode')
                if mode == 3:
                    ts[l['top']] = tf.keras.activations.sigmoid(bt[0])
                elif mode == 6 and '__' not in l.get('debug_info', ''):
                    ts[l['top']] = relu6(bt[0])  # relu6 chain final
                elif mode == 0:
                    ts[l['top']] = tf.keras.layers.ReLU()(bt[0])
                else:
                    ts[l['top']] = bt[0]  # relu6 chain intermediate parts
                pending.remove(l); made += 1
            elif t == 'pool':
                if bt[0] is None: continue
                sx = l.get('stride_x') or 1; sy = l.get('stride_y') or 1
                kx = l.get('size_x') or 2; ky = l.get('size_y') or 2
                if l.get('avg_or_max') == 0:
                    ts[l['top']] = tf.keras.layers.AveragePooling2D((ky, kx), strides=(sy, sx), padding='same')(bt[0])
                else:
                    ts[l['top']] = tf.keras.layers.MaxPooling2D((ky, kx), strides=(sy, sx), padding='same')(bt[0])
                pending.remove(l); made += 1
            elif t == 'concat':
                if any(b is None for b in bt): continue
                ts[l['top']] = tf.keras.layers.Concatenate(axis=-1)(bt)
                pending.remove(l); made += 1
            elif t == 'reduce':
                if bt[0] is None: continue
                # axis_mode 4 (or nd spatial) = global spatial mean in NCHW -> NHWC axes 1,2
                ts[l['top']] = tf.keras.layers.GlobalAveragePooling2D(keepdims=True)(bt[0])
                pending.remove(l); made += 1
            elif t == 'squeeze':
                if bt[0] is None: continue
                ts[l['top']] = tf.keras.layers.Flatten()(bt[0])
                pending.remove(l); made += 1
            elif t == 'inner_product':
                if bt[0] is None: continue
                nB = l['nB']; nC = l['nC']
                wkey = 'blob_weights_f16' if l.get('blob_weights_f16') is not None else 'blob_weights'
                w = blob_f16(blobs[l[wkey]]) if wkey == 'blob_weights_f16' else blob_f32(blobs[l[wkey]])
                bi = l.get('blob_biases')
                if bi is not None and len(blobs[bi]) >= nC * 2:
                    bb = blobs[bi]
                    bias = blob_f32(bb)[:nC] if len(bb) >= nC * 4 else blob_f16(bb)[:nC]
                else:
                    bias = np.zeros(nC, np.float32)
                wk = w.reshape(nC, nB).T  # (in,out)
                x = bt[0]
                if len(x.shape) > 2:
                    x = tf.keras.layers.Flatten()(x)
                dl = tf.keras.layers.Dense(nC, use_bias=True)
                out = dl(x)
                dl.set_weights([wk, bias])
                ts[l['top']] = out
                pending.remove(l); made += 1
            elif t == 'softmax_nd':
                if bt[0] is None: continue
                ts[l['top']] = tf.keras.layers.Softmax()(bt[0])
                pending.remove(l); made += 1
            elif t == 'batchnorm':
                if bt[0] is None: continue
                C = l['C']
                pb = blobs[l['blob_batchnorm_params']]
                p = blob_f32(pb) if len(pb) >= C * 4 * 4 else blob_f16(pb)
                gamma = p[0::4][:C]; beta = p[1::4][:C]
                mean = p[2::4][:C]; var = p[3::4][:C]
                bn = tf.keras.layers.BatchNormalization(epsilon=1e-5)
                out = bn(bt[0])
                bn.set_weights([gamma, beta, mean, var])
                ts[l['top']] = out
                pending.remove(l); made += 1
            elif t == 'elementwise':
                if l.get('operation') == 25 and 'relu6' in l.get('debug_info', ''):
                    if bt[0] is None: continue
                    ts[l['top']] = bt[0]
                    pending.remove(l); continue
                if l.get('operation') == 0:
                    if any(b is None for b in bt): continue
                    ts[l['top']] = tf.keras.layers.Add()(bt)
                    pending.remove(l); made += 1
                else:
                    if bt[0] is None: continue
                    ts[l['top']] = bt[0]; pending.remove(l)
            elif t == 'upsample':
                if bt[0] is None: continue
                shp = ls.get(l['top'], {}) if isinstance(ls, dict) else {}
                th, tw = shp.get('h'), shp.get('w')
                if l.get('use_fractional_scale_factors') and th and tw:
                    ts[l['top']] = tf.keras.layers.Resizing(tw, th, interpolation='bilinear')(bt[0])
                else:
                    ts[l['top']] = tf.keras.layers.UpSampling2D(
                        size=(l['scaling_factor_y'], l['scaling_factor_x']),
                        interpolation='nearest')(bt[0])
                pending.remove(l); made += 1
            elif t == 'transpose':
                if bt[0] is None: continue
                ts[l['top']] = bt[0]  # NHWC already; output passthrough
                pending.remove(l); made += 1
            else:
                if bt and bt[0] is not None:
                    ts[l['top']] = bt[0]; pending.remove(l)
        if made == 0:
            print('stuck layers:', [(l['type'], l['name'], l.get('bottom')) for l in pending][:10])
            break
        made = 0

    # output blob = transpose top or 'Identity'
    out_t = ts['Identity'] if 'Identity' in ts else ts[layers[-1]['top']]
    model = tf.keras.Model(inputs=inp, outputs=out_t)
    model.summary(print_fn=lambda s: None)
    conv = tf.lite.TFLiteConverter.from_keras_model(model)
    conv.target_spec.supported_ops = [tf.lite.OpsSet.TFLITE_BUILTINS]
    tfl = conv.convert()
    open(out_path, 'wb').write(tfl)
    print('wrote', out_path, len(tfl), 'bytes')


if __name__ == '__main__':
    convert(sys.argv[1], sys.argv[2])
