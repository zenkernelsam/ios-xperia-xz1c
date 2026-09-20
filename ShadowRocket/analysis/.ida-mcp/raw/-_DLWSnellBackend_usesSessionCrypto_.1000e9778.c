// -[DLWSnellBackend usesSessionCrypto] @ 0x1000e9778 size=0x84
bool __cdecl -[DLWSnellBackend usesSessionCrypto](DLWSnellBackend *self, SEL a2)
{
  unsigned int v3; // w20
  DLWServer *v4; // x19
  unsigned int version; // w8

  if ( -[DLWSnellBackend isMux](self, "isMux") || -[DLWBackend isDatagram](self, "isDatagram") )
  {
    LOBYTE(v3) = 0;
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    if ( -[DLWServer supportsMux](v4, "supportsMux") && (version = self->version, version <= 6) )
      v3 = 0x74u >> version;
    else
      LOBYTE(v3) = 0;
    objc_release(v4);
  }
  return v3 & 1;
}