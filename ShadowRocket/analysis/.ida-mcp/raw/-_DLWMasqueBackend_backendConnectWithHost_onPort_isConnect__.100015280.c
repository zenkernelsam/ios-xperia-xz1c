// -[DLWMasqueBackend backendConnectWithHost:onPort:isConnect:] @ 0x100015280 size=0x4c
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWMasqueBackend backendConnectWithHost:onPort:isConnect:](
        DLWMasqueBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x19
  __int64 v6; // x20

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  return 1;
}