// -[DLWTcpStream tlsSettingsForTcpSocket:] @ 0x100184d1c
id __cdecl -[DLWTcpStream tlsSettingsForTcpSocket:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackend *v5; // x20
  char v6; // w21
  DLWBackend *v7; // x20

  if ( (-[DLWBaseStream flags](self, "flags", a3) & 0x2000) != 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    v6 = objc_opt_respondsToSelector(v5, "backendTlsSettings");
    objc_release(v5);
    if ( (v6 & 1) != 0 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendTlsSettings](v7, "backendTlsSettings"));
      objc_release(v7);
    }
    else
    {
      v4 = 0;
    }
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream backendPreTlsSettings](self, "backendPreTlsSettings"));
  }
  return objc_autoreleaseReturnValue(v4);
}
