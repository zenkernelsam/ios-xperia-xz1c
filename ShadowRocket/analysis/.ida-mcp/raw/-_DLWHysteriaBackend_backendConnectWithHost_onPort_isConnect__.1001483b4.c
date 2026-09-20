// -[DLWHysteriaBackend backendConnectWithHost:onPort:isConnect:] @ 0x1001483b4 size=0x58
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWHysteriaBackend backendConnectWithHost:onPort:isConnect:](
        DLWHysteriaBackend *self,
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
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  return 1;
}