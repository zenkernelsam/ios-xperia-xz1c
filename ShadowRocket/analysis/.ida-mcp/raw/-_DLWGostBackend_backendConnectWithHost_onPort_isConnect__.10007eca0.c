// -[DLWGostBackend backendConnectWithHost:onPort:isConnect:] @ 0x10007eca0 size=0x88
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWGostBackend backendConnectWithHost:onPort:isConnect:](
        DLWGostBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  -[DLWGostBackend setState:](self, "setState:", 0);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
    self->buf = (wa_buf_s *)calloc(1u, 0x28u);
  return 1;
}