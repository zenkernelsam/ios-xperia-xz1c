// -[DLWTrojanBackend backendHasFailed] @ 0x10013e708 size=0x94
bool __cdecl -[DLWTrojanBackend backendHasFailed](DLWTrojanBackend *self, SEL a2)
{
  unsigned int v3; // w20
  DLWServer *v4; // x19
  DLWWSBackend *v5; // x21

  if ( (-[DLWBackend flags](self, "flags") & 0x10) != 0 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    if ( !-[DLWServer mux](v4, "mux") && (-[DLWBackend flags](self, "flags") & 2) != 0 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
      v3 = !-[DLWWSBackend headerReceived](v5, "headerReceived");
      objc_release(v5);
    }
    else
    {
      LOBYTE(v3) = 0;
    }
    objc_release(v4);
  }
  else
  {
    LOBYTE(v3) = 1;
  }
  return v3;
}