// -[DLWServer parseServerECH] @ 0x100062c28
id __cdecl -[DLWServer parseServerECH](DLWServer *self, SEL a2)
{
  DLWServerECH *v3; // x0
  DLWServerECH *serverECH; // x8
  id v5; // x0
  void *v6; // x20

  v3 = -[DLWServerECH initWithString:](objc_alloc(&OBJC_CLASS___DLWServerECH), "initWithString:", self->_ech);
  serverECH = self->_serverECH;
  self->_serverECH = v3;
  objc_release(serverECH);
  if ( -[DLWServerECH needsHost](self->_serverECH, "needsHost") )
  {
    if ( -[DLWServer supportsPluginTLS](self, "supportsPluginTLS")
      && !-[DLWServer supportsSelfTLS](self, "supportsSelfTLS") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginTLSPeerWithAllowInsecure:](self, "pluginTLSPeerWithAllowInsecure:", 0));
    }
    else
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWServer tlsPeerWithAllowInsecure:](self, "tlsPeerWithAllowInsecure:", 0));
    }
    v6 = v5;
    -[DLWServerECH setLookupHost:](self->_serverECH, "setLookupHost:", v5);
    objc_release(v6);
  }
  return objc_retainAutoreleaseReturnValue(self->_serverECH);
}
