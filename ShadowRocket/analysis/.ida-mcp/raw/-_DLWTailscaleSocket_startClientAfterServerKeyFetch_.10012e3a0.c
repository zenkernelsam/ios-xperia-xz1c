// -[DLWTailscaleSocket startClientAfterServerKeyFetch] @ 0x10012e3a0
void __cdecl -[DLWTailscaleSocket startClientAfterServerKeyFetch](DLWTailscaleSocket *self, SEL a2)
{
  $7DE64F37DEF78EC122BA92DEA958B31F *p_keys; // x22
  unsigned __int8 *eph_private; // x20
  unsigned __int8 *eph_public; // x21
  NSString *v6; // x20
  NSString *v7; // x20
  NSString *v8; // x22
  char *v9; // x21
  DLWServer *v10; // x20
  tailscale_client *v11; // x0
  DLWLogger *v12; // x20
  const __CFString *v13; // x2
  DLWLogger *v14; // x20
  __int64 v15; // [xsp+0h] [xbp-100h] BYREF
  __int128 v16; // [xsp+60h] [xbp-A0h] BYREF
  char *__s[2]; // [xsp+A0h] [xbp-60h]
  char v18; // [xsp+B8h] [xbp-48h]
  unsigned __int8 v19; // [xsp+BAh] [xbp-46h]

  p_keys = &self->_keys;
  *(_OWORD *)self->_keys.machine_private = 0u;
  *(_OWORD *)&self->_keys.machine_private[16] = 0u;
  *(_OWORD *)self->_keys.machine_public = 0u;
  *(_OWORD *)&self->_keys.machine_public[16] = 0u;
  *(_OWORD *)self->_keys.node_private = 0u;
  *(_OWORD *)&self->_keys.node_private[16] = 0u;
  *(_OWORD *)self->_keys.node_public = 0u;
  *(_OWORD *)&self->_keys.node_public[16] = 0u;
  *(_OWORD *)&self->_keys.eph_private[16] = 0u;
  *(_OWORD *)&self->_keys.eph_public[16] = 0u;
  *(_OWORD *)self->_keys.eph_private = 0u;
  eph_private = self->_keys.eph_private;
  *(_OWORD *)self->_keys.eph_public = 0u;
  eph_public = self->_keys.eph_public;
  -[DLWTailscaleSocket loadOrCreatePersistentKeys](self, "loadOrCreatePersistentKeys");
  control_generate_keypair(eph_private, eph_public);
  v6 = objc_retainAutoreleasedReturnValue(
         -[DLWTailscaleSocket controlURL](
           self,
           "controlURL",
           sub_10012E66C,
           sub_10012E674,
           sub_10012E67C,
           sub_10012E684,
           sub_10012E68C,
           sub_10012E694,
           sub_10012E69C,
           sub_10012E6A4,
           0,
           0,
           sub_10012E6AC,
           sub_10012E778,
           *(_QWORD *)p_keys->node_private,
           *(_QWORD *)&p_keys->node_private[8],
           *(_QWORD *)&p_keys->node_private[16],
           *(_QWORD *)&p_keys->node_private[24],
           0,
           0,
           0,
           0,
           0,
           0,
           0,
           0));
  __s[0] = (char *)-[NSString UTF8String](objc_retainAutorelease(v6), "UTF8String");
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket authKey](self, "authKey"));
  if ( -[NSString length](v7, "length") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket authKey](self, "authKey"));
    v9 = -[NSString UTF8String](objc_retainAutorelease(v8), "UTF8String");
    objc_release(v8);
  }
  else
  {
    v9 = 0;
  }
  __s[1] = v9;
  objc_release(v7);
  v18 = 1;
  v10 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v19 = -[DLWServer ota](v10, "ota");
  objc_release(v10);
  v11 = (tailscale_client *)tailscale_client_new(&v16, &v15, self);
  self->_tc = v11;
  if ( v11 )
  {
    -[DLWTailscaleSocket setupTimer](self, "setupTimer");
    -[DLWTailscaleSocket prepareUDPTransportForCurrentNetwork](self, "prepareUDPTransportForCurrentNetwork");
    if ( (control_start_ts2021_login((int)self->_tc->var1, __s[0]) & 1) != 0 )
    {
      -[DLWTailscaleSocket startControlConnection](self, "startControlConnection");
      -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
      return;
    }
    if ( byte_100804E10 == 1 )
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v14, "log:format:", 0, CFSTR("tailscale: failed to start TS2021 login"));
      objc_release(v14);
    }
    v13 = CFSTR("control login start failed");
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v12, "log:format:", 0, CFSTR("tailscale: failed to create client"));
      objc_release(v12);
    }
    v13 = CFSTR("client creation failed");
  }
  -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", v13);
}
