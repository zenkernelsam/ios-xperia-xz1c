// -[DLWUdpRelaySocket finalHost] @ 0x1000b4010
NSString *__cdecl -[DLWUdpRelaySocket finalHost](DLWUdpRelaySocket *self, SEL a2)
{
  NSString *finalHost; // x0
  NSString *v4; // x19
  DLWServer *v5; // x21
  id v6; // x20
  NSString *v7; // x0
  NSString *v8; // x8
  void *v9; // x21
  NSString *v10; // x0
  NSString *v11; // x8

  finalHost = self->_finalHost;
  if ( finalHost )
  {
    v4 = objc_retain(finalHost);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer last](v5, "last"));
    objc_release(v5);
    if ( (unsigned int)objc_msgSend(v6, "supportsPlugin") )
    {
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
      v8 = self->_finalHost;
      self->_finalHost = v7;
      objc_release(v8);
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "port"));
      self->_finalPort = (unsigned __int16)objc_msgSend(v9, "intValue");
      objc_release(v9);
    }
    else
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "finalHost"));
      v11 = self->_finalHost;
      self->_finalHost = v10;
      objc_release(v11);
      self->_finalPort = (unsigned __int16)objc_msgSend(v6, "finalPort");
    }
    v4 = objc_retain(self->_finalHost);
    objc_release(v6);
  }
  return objc_autoreleaseReturnValue(v4);
}
