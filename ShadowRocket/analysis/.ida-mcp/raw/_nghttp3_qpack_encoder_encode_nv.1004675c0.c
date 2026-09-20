// _nghttp3_qpack_encoder_encode_nv @ 0x1004675c0
__int64 __fastcall nghttp3_qpack_encoder_encode_nv(
        __int64 a1,
        __int64 *a2,
        __int64 *a3,
        __int64 a4,
        __int64 a5,
        unsigned __int8 **a6,
        __int64 a7,
        __int64 a8)
{
  unsigned __int8 *v14; // x20
  unsigned __int8 *v15; // x25
  __int64 v16; // x27
  __int64 v17; // x23
  int v19; // w9
  __int64 v20; // x25
  __int64 i; // x28
  __int64 result; // x0
  int v24; // t1
  __int64 v25; // x20
  bool v27; // w8
  unsigned __int64 v28; // x8
  __int64 v29; // x9
  __int64 v30; // x24
  __int64 v31; // x23
  _QWORD *v32; // x0
  __int64 v33; // x2
  __int64 v34; // x8
  __int64 v35; // x8
  __int64 v36; // x0
  __int64 v37; // x8
  __int64 v38; // x9
  __int64 v39; // x8
  __int64 v40; // x9
  __int64 v41; // x8
  __int64 v42; // x8
  __int64 v43; // x8
  __int64 v44; // x0
  __int64 v45; // x1
  __int64 v46; // x2
  __int64 v47; // x3
  __int64 v48; // [xsp+0h] [xbp-80h]
  __int64 v51; // [xsp+18h] [xbp-68h] BYREF
  int v52; // [xsp+20h] [xbp-60h]
  __int64 v53; // [xsp+28h] [xbp-58h]

  v14 = *a6;
  v15 = a6[2];
  v16 = (int)sub_100467F08(*a6, v15);
  if ( ((_BYTE)a6[4] & 1) != 0 )
  {
    v17 = 2;
    goto LABEL_33;
  }
  if ( (int)v16 <= 54 )
  {
    if ( (int)v16 > 42 )
    {
      if ( (_DWORD)v16 != 43 )
      {
        if ( (_DWORD)v16 == 45 )
        {
LABEL_22:
          v17 = 2;
          goto LABEL_34;
        }
LABEL_29:
        if ( (unsigned int)v16 >= 0x3E8 && ((_BYTE)a6[4] & 8) == 0 )
        {
          v17 = 0;
          goto LABEL_40;
        }
        goto LABEL_32;
      }
    }
    else
    {
      if ( (_DWORD)v16 == -1 )
      {
        v19 = *(_DWORD *)(a1 + 1024);
        if ( v19 != 1 )
        {
          if ( v19 )
          {
            v44 = nghttp3_unreachable_fail("nghttp3_qpack.c", 1333, "qpack_encoder_decide_indexing_mode");
            return nghttp3_qpack_encoder_write_field_section_prefix(v44, v45, v46, v47);
          }
          if ( ((_BYTE)a6[4] & 8) == 0 )
          {
            v48 = a7;
            v17 = 0;
            goto LABEL_47;
          }
        }
        goto LABEL_32;
      }
      if ( (_DWORD)v16 != 8 )
        goto LABEL_29;
    }
  }
  else
  {
    if ( (unsigned int)(v16 - 68) <= 0x11 )
    {
      if ( ((1 << (v16 - 68)) & 0x208C8) != 0 )
        goto LABEL_23;
      if ( (_DWORD)v16 == 68 )
      {
        if ( (unsigned __int64)a6[3] >= 0x14 )
          goto LABEL_32;
        goto LABEL_22;
      }
    }
    if ( (unsigned int)(v16 - 1000) <= 8 && ((1 << (v16 + 24)) & 0x1C1) != 0 )
      goto LABEL_32;
    if ( (_DWORD)v16 != 55 )
      goto LABEL_29;
  }
LABEL_23:
  if ( ((_BYTE)a6[4] & 8) != 0 )
  {
LABEL_32:
    v17 = &a6[3][(_QWORD)v15 + 32] <= (unsigned __int8 *)((unsigned __int64)(3LL * *(_QWORD *)(a1 + 80)) >> 2);
LABEL_33:
    if ( (unsigned int)v16 <= 0x62 )
      goto LABEL_34;
LABEL_40:
    v48 = a7;
    if ( (int)v16 > 1006 )
    {
      if ( (_DWORD)v16 == 1007 )
      {
        i = 1128642621;
        goto LABEL_52;
      }
      if ( (_DWORD)v16 == 1008 )
      {
        i = 2498028297LL;
        goto LABEL_52;
      }
    }
    else
    {
      if ( (_DWORD)v16 == 1000 )
      {
        i = 2952701295LL;
        goto LABEL_52;
      }
      if ( (_DWORD)v16 == 1006 )
      {
        i = 1011170994;
LABEL_52:
        v20 = -1;
        goto LABEL_53;
      }
    }
LABEL_47:
    for ( i = 2166136261LL; v15; --v15 )
    {
      v24 = *v14++;
      i = 16777619 * ((unsigned int)i ^ v24);
    }
    goto LABEL_52;
  }
  v17 = 0;
LABEL_34:
  nghttp3_qpack_lookup_stable(&v51, a6, v16, v17);
  v20 = v51;
  if ( v51 != -1 && v52 != 0 )
    return sub_100467E14(a4, 192, v51, 6, *(_QWORD *)(a1 + 48));
  v48 = a7;
  i = dword_10066A910[4 * v16 + 3];
LABEL_53:
  if ( (unsigned __int64)nghttp3_map_size(a1 + 624) > 0x7CF )
  {
    if ( v20 != -1 )
      return sub_1004696A8(a1, a4, (32 * ((_BYTE)a6[4] & 1)) | 0x50u, v20, 4, a6);
    return sub_1004698C4(a1, a4, (16 * ((_BYTE)a6[4] & 1)) | 0x20u, 3, a6);
  }
  nghttp3_qpack_encoder_lookup_dtable(&v51, a1, a6, v16, i, v17, *(_QWORD *)(a1 + 848), a8);
  v25 = v51;
  v27 = (_DWORD)v17 != 1 || v53 != -1;
  if ( v51 == -1 || !v52 )
  {
    if ( v20 != -1 )
    {
      if ( v27 || !(unsigned int)sub_10046BE9C(a1, &a6[3][(_QWORD)a6[2] + 32], *a3) )
        return sub_1004696A8(a1, a4, (32 * ((_BYTE)a6[4] & 1)) | 0x50u, v20, 4, a6);
      result = sub_1004696A8(a1, a5, 192, v20, 6, a6);
      if ( (_DWORD)result )
        return result;
      result = nghttp3_qpack_encoder_dtable_static_add(a1, v20, a6, i);
      if ( (_DWORD)result )
        return result;
      if ( !(_DWORD)a8 )
        return sub_1004696A8(a1, a4, (32 * ((_BYTE)a6[4] & 1)) | 0x50u, v20, 4, a6);
LABEL_103:
      v36 = nghttp3_qpack_context_dtable_top(a1);
      v37 = *a2;
      v38 = *(_QWORD *)(v36 + 40);
      if ( *a2 <= (unsigned __int64)(v38 + 1) )
        v37 = v38 + 1;
      *a2 = v37;
      v39 = *a3;
      v40 = *(_QWORD *)(v36 + 40);
      if ( *a3 >= (unsigned __int64)(v40 + 1) )
        v39 = v40 + 1;
      *a3 = v39;
      return nghttp3_qpack_encoder_write_dynamic_indexed(a1, a4, *(_QWORD *)(v36 + 40), v48);
    }
    if ( v51 != -1 )
    {
      if ( !v27 )
      {
        if ( (_DWORD)a8 )
          v33 = *a3;
        else
          v33 = v51 + 1 < (unsigned __int64)*a3 ? v51 + 1 : *a3;
        if ( (unsigned int)sub_10046BE9C(a1, &a6[3][(_QWORD)a6[2] + 32], v33) )
        {
          result = sub_1004696A8(a1, a5, 128, *(_QWORD *)(a1 + 96) + ~v25, 6, a6);
          if ( (_DWORD)result )
            return result;
          if ( (_DWORD)a8 )
          {
            result = nghttp3_qpack_encoder_dtable_dynamic_add(a1, v25, a6, i);
            if ( (_DWORD)result )
              return result;
            goto LABEL_103;
          }
          v41 = *a3;
          if ( *a3 >= (unsigned __int64)(v25 + 1) )
            v41 = v25 + 1;
          *a3 = v41;
          result = nghttp3_qpack_encoder_dtable_dynamic_add(a1, v25, a6, i);
          if ( (_DWORD)result )
            return result;
        }
      }
      v42 = *a2;
      if ( *a2 <= (unsigned __int64)(v25 + 1) )
        v42 = v25 + 1;
      *a2 = v42;
      v43 = *a3;
      if ( *a3 >= (unsigned __int64)(v25 + 1) )
        v43 = v25 + 1;
      *a3 = v43;
      return nghttp3_qpack_encoder_write_dynamic_indexed_name(a1, a4, v25, v48, a6);
    }
    if ( !v27 && (unsigned int)sub_10046BE9C(a1, &a6[3][(_QWORD)a6[2] + 32], *a3) )
    {
      result = nghttp3_qpack_encoder_dtable_literal_add(a1, a6, v16, i);
      if ( (_DWORD)result )
        return result;
      result = sub_1004698C4(a1, a5, 64, 5, a6);
      if ( (_DWORD)result )
        return result;
      if ( (_DWORD)a8 )
        goto LABEL_103;
    }
    return sub_1004698C4(a1, a4, (16 * ((_BYTE)a6[4] & 1)) | 0x20u, 3, a6);
  }
  if ( (_DWORD)a8 )
  {
    v28 = *(_QWORD *)(a1 + 80);
    v29 = v28 >> 3;
    if ( v28 >> 3 >= 0x200 )
      v29 = 512;
    v30 = v48;
    if ( *(_QWORD *)(a1 + 64) - *(_QWORD *)(nghttp3_qpack_context_dtable_get(a1, v51) + 32) > v28 - v29 )
    {
      v31 = *a3;
      v32 = (_QWORD *)nghttp3_qpack_context_dtable_get(a1, v25);
      if ( (unsigned int)sub_10046BE9C(a1, *(_QWORD *)(*v32 + 16LL) + *(_QWORD *)(v32[1] + 16LL) + 32LL, v31) )
      {
        result = nghttp3_qpack_encoder_write_duplicate_insert(a1, a5, v25);
        if ( (_DWORD)result )
          return result;
        result = nghttp3_qpack_encoder_dtable_duplicate_add(a1, v25);
        if ( (_DWORD)result )
          return result;
        v25 = *(_QWORD *)(nghttp3_qpack_context_dtable_top(a1) + 40);
      }
    }
  }
  else
  {
    v30 = v48;
  }
  v34 = *a2;
  if ( *a2 <= (unsigned __int64)(v25 + 1) )
    v34 = v25 + 1;
  *a2 = v34;
  v35 = *a3;
  if ( *a3 >= (unsigned __int64)(v25 + 1) )
    v35 = v25 + 1;
  *a3 = v35;
  return nghttp3_qpack_encoder_write_dynamic_indexed(a1, a4, v25, v30);
}
