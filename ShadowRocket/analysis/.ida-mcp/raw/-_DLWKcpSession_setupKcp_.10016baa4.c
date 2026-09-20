// -[DLWKcpSession setupKcp] @ 0x10016baa4 size=0x6e0
void __cdecl -[DLWKcpSession setupKcp](DLWKcpSession *self, SEL a2)
{
  __int64 v3; // x0
  IKCPCB *v4; // x0
  DLWServer *v5; // x21
  NSDictionary *v6; // x22
  DLWKcpConfig *v7; // x19
  NSString *v8; // x21
  NSString *v9; // x22
  DLWKcpBlockCrypt *v10; // x0
  DLWKcpBlockCrypt *block; // x8
  DLWKcpBlockCrypt *v12; // x0
  unsigned __int8 v13; // w0
  unsigned __int64 v14; // x9
  unsigned __int64 v15; // x8
  unsigned int v16; // w21
  unsigned int v17; // w23
  ReedSolomon *v18; // x22
  int v19; // w0
  int v20; // w3
  __int128 v21; // q0
  void *v22; // x8
  __int64 v23; // x9
  void *v24; // x8
  __int64 v25; // x9
  void *v26; // x8
  __int64 v27; // x9
  unsigned int v28; // w21
  unsigned int v29; // w0
  std::__shared_weak_count *v30; // x21
  unsigned __int64 *v31; // x8
  unsigned __int64 v32; // x9
  NSString *v33; // x21
  unsigned __int8 v34; // w22
  __int64 v35; // x21
  __int64 v36; // x22
  NSString *v37; // x21
  unsigned __int8 v38; // w22
  NSString *v39; // x21
  unsigned __int8 v40; // w22
  IKCPCB *kcp; // x23
  __int64 v42; // x4
  __int64 v43; // x24
  __int64 v44; // x2
  signed int v45; // w21
  __int64 v46; // x2
  NSMutableDictionary *v47; // x21
  NSString *v48; // x21
  unsigned int v49; // w22
  __int128 v50; // [xsp+0h] [xbp-110h] BYREF
  fecPacket *v51; // [xsp+10h] [xbp-100h]
  __int128 v52; // [xsp+18h] [xbp-F8h]
  unsigned int v53; // [xsp+28h] [xbp-E8h]
  __int64 v54; // [xsp+30h] [xbp-E0h]
  int v55; // [xsp+38h] [xbp-D8h]
  __int128 v56; // [xsp+40h] [xbp-D0h] BYREF
  void *v57; // [xsp+50h] [xbp-C0h]
  __int64 v58; // [xsp+58h] [xbp-B8h]
  __int128 v59; // [xsp+60h] [xbp-B0h] BYREF
  void *v60; // [xsp+70h] [xbp-A0h]
  __int64 v61; // [xsp+78h] [xbp-98h]
  __int128 v62; // [xsp+80h] [xbp-90h] BYREF
  void *v63; // [xsp+90h] [xbp-80h]
  __int128 v64; // [xsp+98h] [xbp-78h] BYREF
  void *v65; // [xsp+A8h] [xbp-68h]
  __int64 v66; // [xsp+B0h] [xbp-60h]
  __int128 *v67; // [xsp+B8h] [xbp-58h] BYREF

  v3 = arc4random();
  v4 = (IKCPCB *)ikcp_create(v3, self);
  self->kcp = v4;
  v4->var47 = sub_10016C204;
  self->kcp->var45 = 1;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](v5, "pluginParam"));
  v7 = objc_retainAutoreleasedReturnValue(+[DLWKcpConfig configWithDictionary:](&OBJC_CLASS___DLWKcpConfig, "configWithDictionary:", v6));
  objc_release(v6);
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWKcpConfig crypt](v7, "crypt"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWKcpConfig key](v7, "key"));
  v10 = (DLWKcpBlockCrypt *)objc_retainAutoreleasedReturnValue(
                              +[DLWKcpBlockCrypt blockWithCryptor:password:](
                                &OBJC_CLASS___DLWKcpBlockCrypt,
                                "blockWithCryptor:password:",
                                v8,
                                v9));
  block = self->block;
  self->block = v10;
  objc_release(block);
  objc_release(v9);
  objc_release(v8);
  v12 = self->block;
  if ( !v12 )
  {
    v15 = 0;
    self->aeadMode = 0;
    self->noceSize = 16;
LABEL_6:
    v14 = 20;
    goto LABEL_7;
  }
  v13 = -[DLWKcpBlockCrypt aeadMode](v12, "aeadMode");
  self->aeadMode = v13 & 1;
  if ( (v13 & 1) == 0 )
  {
    v15 = 0;
    self->noceSize = 16;
    goto LABEL_6;
  }
  v14 = 12;
  self->noceSize = 12;
  v15 = 16;
LABEL_7:
  self->overheadSize = v14;
  self->tagSize = v15;
  if ( -[DLWKcpConfig datashard](v7, "datashard") < 1 || -[DLWKcpConfig parityshard](v7, "parityshard") < 1 )
  {
    -[DLWKcpSession setDataShards:](self, "setDataShards:", 0);
    -[DLWKcpSession setParityShards:](self, "setParityShards:", 0);
  }
  else
  {
    v16 = -[DLWKcpConfig datashard](v7, "datashard");
    v17 = -[DLWKcpConfig parityshard](v7, "parityshard");
    v18 = (ReedSolomon *)-[DLWKcpConfig datashard](v7, "datashard");
    v19 = -[DLWKcpConfig parityshard](v7, "parityshard");
    FEC::New((__int64 *)&v50, (FEC *)(3 * (v17 + v16)), v18, v19, v20);
    sub_100171128(&self->fec);
    *(_OWORD *)&self->fec.rx.__begin_ = v50;
    self->fec.rx.var0.__cap_ = v51;
    v51 = 0;
    v50 = 0u;
    v21 = v52;
    self->fec.next = v53;
    *(_QWORD *)&self->fec.enc.m_dataShards = v54;
    self->fec.enc.m_totalShards = v55;
    *(_OWORD *)&self->fec.rxlimit = v21;
    sub_100171190(&self->fec.enc.m);
    *(_OWORD *)&self->fec.enc.m.data.__begin_ = v56;
    v22 = v57;
    v23 = v58;
    v57 = 0;
    v56 = 0u;
    self->fec.enc.m.data.var0.__cap_ = v22;
    *(_QWORD *)&self->fec.enc.m.rows = v23;
    sub_100171190(&self->fec.enc.tree);
    *(_OWORD *)&self->fec.enc.tree.m_root.m_matrix.data.__begin_ = v59;
    v24 = v60;
    v25 = v61;
    v60 = 0;
    v59 = 0u;
    self->fec.enc.tree.m_root.m_matrix.data.var0.__cap_ = v24;
    *(_QWORD *)&self->fec.enc.tree.m_root.m_matrix.rows = v25;
    sub_100171190(&self->fec.enc.tree.m_root.m_children);
    *(_OWORD *)&self->fec.enc.tree.m_root.m_children.__begin_ = v62;
    self->fec.enc.tree.m_root.m_children.var0.__cap_ = v63;
    v63 = 0;
    v62 = 0u;
    sub_100171190(&self->fec.enc.parity);
    *(_OWORD *)&self->fec.enc.parity.__begin_ = v64;
    v26 = v65;
    v27 = v66;
    v65 = 0;
    v64 = 0u;
    self->fec.enc.parity.var0.__cap_ = v26;
    *(_QWORD *)&self->fec.paws = v27;
    v67 = &v64;
    sub_100171244(&v67);
    v67 = &v62;
    sub_100171244(&v67);
    v67 = &v59;
    sub_100171244(&v67);
    v67 = &v56;
    sub_100171244(&v67);
    v67 = &v50;
    sub_1001712B4(&v67);
    v28 = -[DLWKcpConfig datashard](v7, "datashard");
    v29 = -[DLWKcpConfig parityshard](v7, "parityshard");
    v50 = 0u;
    sub_10016C660(&self->shards, (int)(v29 + v28), &v50);
    v30 = (std::__shared_weak_count *)*((_QWORD *)&v50 + 1);
    if ( *((_QWORD *)&v50 + 1) )
    {
      v31 = (unsigned __int64 *)(*((_QWORD *)&v50 + 1) + 8LL);
      do
        v32 = __ldaxr(v31);
      while ( __stlxr(v32 - 1, v31) );
      if ( !v32 )
      {
        ((void (__fastcall *)(std::__shared_weak_count *))v30->__on_zero_shared)(v30);
        std::__shared_weak_count::__release_weak(v30);
      }
    }
    -[DLWKcpSession setDataShards:](self, "setDataShards:", (unsigned __int8)-[DLWKcpConfig datashard](v7, "datashard"));
    -[DLWKcpSession setParityShards:](
      self,
      "setParityShards:",
      (unsigned __int8)-[DLWKcpConfig parityshard](v7, "parityshard"));
  }
  -[DLWKcpSession setDscp:](self, "setDscp:", -[DLWKcpConfig dscp](v7, "dscp"));
  v33 = objc_retainAutoreleasedReturnValue(-[DLWKcpConfig mode](v7, "mode"));
  v34 = -[NSString isEqualToString:](v33, "isEqualToString:", CFSTR("fast"));
  objc_release(v33);
  if ( (v34 & 1) != 0 )
  {
    v35 = 0;
    v36 = 30;
LABEL_23:
    kcp = self->kcp;
    v42 = 1;
    v43 = 2;
    goto LABEL_24;
  }
  v37 = objc_retainAutoreleasedReturnValue(-[DLWKcpConfig mode](v7, "mode"));
  v38 = -[NSString isEqualToString:](v37, "isEqualToString:", CFSTR("fast2"));
  objc_release(v37);
  if ( (v38 & 1) != 0 )
  {
    v36 = 20;
LABEL_22:
    v35 = 1;
    goto LABEL_23;
  }
  v39 = objc_retainAutoreleasedReturnValue(-[DLWKcpConfig mode](v7, "mode"));
  v40 = -[NSString isEqualToString:](v39, "isEqualToString:", CFSTR("fast3"));
  objc_release(v39);
  if ( (v40 & 1) != 0 )
  {
    v36 = 10;
    goto LABEL_22;
  }
  v48 = objc_retainAutoreleasedReturnValue(-[DLWKcpConfig mode](v7, "mode"));
  v49 = -[NSString isEqualToString:](v48, "isEqualToString:", CFSTR("custom"));
  objc_release(v48);
  if ( !v49 )
  {
    v35 = 0;
    v36 = 40;
    goto LABEL_23;
  }
  if ( !-[DLWKcpConfig interval](v7, "interval") )
    -[DLWKcpConfig setInterval:](v7, "setInterval:", 50);
  if ( !-[DLWKcpConfig resend](v7, "resend") )
    -[DLWKcpConfig setResend:](v7, "setResend:", 2);
  kcp = self->kcp;
  v35 = -[DLWKcpConfig nodelay](v7, "nodelay");
  v36 = -[DLWKcpConfig interval](v7, "interval");
  v43 = -[DLWKcpConfig resend](v7, "resend");
  v42 = -[DLWKcpConfig nocongestion](v7, "nocongestion");
LABEL_24:
  ikcp_nodelay(kcp, v35, v36, v43, v42);
  if ( -[DLWKcpConfig mtu](v7, "mtu") )
    ikcp_setmtu(self->kcp, -[DLWKcpConfig mtu](v7, "mtu"));
  if ( -[DLWKcpConfig rcvwnd](v7, "rcvwnd") >= 1 && -[DLWKcpConfig sndwnd](v7, "sndwnd") >= 1 )
    ikcp_wndsize(self->kcp, -[DLWKcpConfig sndwnd](v7, "sndwnd"), -[DLWKcpConfig rcvwnd](v7, "rcvwnd"));
  if ( -[DLWKcpConfig keepalive](v7, "keepalive") < 1 )
    v44 = 10000;
  else
    v44 = 1000 * (unsigned int)-[DLWKcpConfig keepalive](v7, "keepalive");
  -[DLWKcpSession setKeepalive:](self, "setKeepalive:", v44);
  if ( -[DLWKcpConfig autoexpire](v7, "autoexpire") >= 1 )
  {
    v45 = 1000 * -[DLWKcpConfig autoexpire](v7, "autoexpire");
    if ( v45 <= -[DLWKcpSession keepalive](self, "keepalive") )
      v46 = 0;
    else
      v46 = (unsigned int)(v45 / -[DLWKcpSession keepalive](self, "keepalive"));
    -[DLWKcpSession setMaxNoops:](self, "setMaxNoops:", v46);
  }
  -[DLWKcpSession setKcpVersion:](self, "setKcpVersion:", (unsigned __int8)-[DLWKcpConfig smuxver](v7, "smuxver"));
  -[DLWKcpSession setNocomp:](self, "setNocomp:", -[DLWKcpConfig nocomp](v7, "nocomp"));
  if ( -[DLWKcpSession kcpVersion](self, "kcpVersion") == 2 )
  {
    v47 = objc_retainAutoreleasedReturnValue(
            +[NSMutableDictionary dictionaryWithCapacity:](
              &OBJC_CLASS___NSMutableDictionary,
              "dictionaryWithCapacity:",
              10));
    -[DLWKcpSession setStreams:](self, "setStreams:", v47);
    objc_release(v47);
  }
  if ( !-[DLWKcpSession nocomp](self, "nocomp") )
    -[DLWKcpSession setupSnappy](self, "setupSnappy");
  objc_release(v7);
}