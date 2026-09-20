// -[DLWServer backendPluginTlsSettings] @ 0x1000ae378
id __cdecl -[DLWServer backendPluginTlsSettings](DLWServer *self, SEL a2)
{
  id v3; // x0
  void *v4; // x19
  id v5; // x20
  DLWBackendTLSConfig *v6; // x22

  v3 = objc_retainAutoreleasedReturnValue(objc_getAssociatedObject(self, &unk_100801559));
  v4 = v3;
  if ( v3 )
  {
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "settings"));
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer _backendPluginTlsSettings](self, "_backendPluginTlsSettings"));
    if ( v5 )
    {
      v6 = -[DLWBackendTLSConfig initWithSettings:](
             objc_alloc(&OBJC_CLASS___DLWBackendTLSConfig),
             "initWithSettings:",
             v5);
      objc_setAssociatedObject(self, &unk_100801559, v6, (void *)1);
      objc_release(v6);
    }
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
