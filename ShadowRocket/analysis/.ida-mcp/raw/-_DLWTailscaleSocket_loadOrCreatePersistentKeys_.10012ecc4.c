// -[DLWTailscaleSocket loadOrCreatePersistentKeys] @ 0x10012ecc4
void __cdecl -[DLWTailscaleSocket loadOrCreatePersistentKeys](DLWTailscaleSocket *self, SEL a2)
{
  DLWServer *v3; // x21
  NSString *v4; // x22
  DLWServer *v5; // x23
  NSString *v6; // x24
  int v7; // w25
  __int64 v8; // x26
  bool v9; // zf
  bool v10; // zf
  __int64 v12; // [xsp+8h] [xbp-78h] BYREF
  __int128 v13; // [xsp+10h] [xbp-70h]
  __int128 v14; // [xsp+20h] [xbp-60h]

  if ( !-[DLWTailscaleSocket loadPersistentKeys](self, "loadPersistentKeys") )
  {
    control_generate_keypair(&self->_keys, self->_keys.machine_public);
    v12 = 32;
    v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServer privateKey](v3, "privateKey"));
    if ( -[NSString length](v4, "length") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServer privateKey](v5, "privateKey"));
      v7 = wireguard_base64_decode(
             -[NSString UTF8String](objc_retainAutorelease(v6), "UTF8String"),
             self->_keys.node_private,
             &v12);
      v8 = v12;
      objc_release(v6);
      objc_release(v5);
      objc_release(v4);
      objc_release(v3);
      if ( v7 && v8 == 32 )
      {
        v13 = 0u;
        v14 = 0u;
        v9 = !*(_QWORD *)self->_keys.node_private && *(_QWORD *)&self->_keys.node_private[8] == 0;
        v10 = v9 && *(_QWORD *)&self->_keys.node_private[16] == 0;
        if ( !v10 || *(_QWORD *)&self->_keys.node_private[24] != 0 )
        {
          sub_1002B8824(self->_keys.node_public, self->_keys.node_private, &unk_10055F866);
LABEL_18:
          -[DLWTailscaleSocket savePersistentKeys](self, "savePersistentKeys");
          return;
        }
      }
    }
    else
    {
      objc_release(v4);
      objc_release(v3);
    }
    control_generate_keypair(self->_keys.node_private, self->_keys.node_public);
    goto LABEL_18;
  }
}
