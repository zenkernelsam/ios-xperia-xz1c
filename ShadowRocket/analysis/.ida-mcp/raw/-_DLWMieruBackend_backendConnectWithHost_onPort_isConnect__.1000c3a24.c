// -[DLWMieruBackend backendConnectWithHost:onPort:isConnect:] @ 0x1000c3a24 size=0xc0
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWMieruBackend backendConnectWithHost:onPort:isConnect:](
        DLWMieruBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x19
  __int64 v6; // x20
  void *v8; // x19

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWMieruBackend setRequestSent:](self, "setRequestSent:", 0);
  -[DLWMieruBackend setResponseReceived:](self, "setResponseReceived:", 0);
  -[DLWMieruBackend setRepCode:](self, "setRepCode:", 255);
  -[DLWMieruBackend setAtyp:](self, "setAtyp:", 0);
  -[DLWMieruBackend setState:](self, "setState:", 0);
  -[DLWMieruBackend setPendingLength:](self, "setPendingLength:", 0);
  v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
  -[DLWMieruBackend setBuffer:](self, "setBuffer:", v8);
  objc_release(v8);
  return 1;
}