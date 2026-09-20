// -[DLWServer hasUdpOverTcp] @ 0x100066940
bool __cdecl -[DLWServer hasUdpOverTcp](DLWServer *self, SEL a2)
{
  id v2; // x0
  void *v3; // x19
  void *v4; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServer forward](self, "forward"));
  if ( v2 )
  {
    v3 = v2;
    while ( 1 )
    {
      if ( !(unsigned int)objc_msgSend(v3, "supportsRelay") )
      {
        LOBYTE(v4) = 0;
        goto LABEL_10;
      }
      if ( !(unsigned int)objc_msgSend(v3, "supportsOverUdp") )
        break;
      v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "forward"));
      objc_release(v3);
      v3 = v4;
      if ( !v4 )
        goto LABEL_10;
    }
    LOBYTE(v4) = 1;
LABEL_10:
    objc_release(v3);
  }
  else
  {
    LOBYTE(v4) = 0;
  }
  return (char)v4;
}
