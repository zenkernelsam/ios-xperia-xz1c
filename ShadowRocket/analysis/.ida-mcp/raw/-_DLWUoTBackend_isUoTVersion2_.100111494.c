// -[DLWUoTBackend isUoTVersion2] @ 0x100111494 size=0x58
bool __cdecl -[DLWUoTBackend isUoTVersion2](DLWUoTBackend *self, SEL a2)
{
  DLWServer *v3; // x20
  bool v4; // w19

  if ( !-[DLWBackend isDatagram](self, "isDatagram") )
    return 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v4 = -[DLWServer uot](v3, "uot") == 2;
  objc_release(v3);
  return v4;
}