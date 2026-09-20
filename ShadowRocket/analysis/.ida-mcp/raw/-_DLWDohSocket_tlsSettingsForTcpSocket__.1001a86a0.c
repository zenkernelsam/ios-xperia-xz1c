// -[DLWDohSocket tlsSettingsForTcpSocket:] @ 0x1001a86a0 size=0xcc
id __cdecl -[DLWDohSocket tlsSettingsForTcpSocket:](DLWDohSocket *self, SEL a2, id a3)
{
  DLWBackend *v4; // x20
  DLWBackend *v5; // x20
  char v6; // w21
  DLWBackend *v7; // x20
  id v8; // x19

  v4 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend", a3));
  objc_release(v4);
  if ( !v4 )
  {
    if ( (self->flags & 2) != 0 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket backendPreTlsSettings](self, "backendPreTlsSettings"));
      return objc_autoreleaseReturnValue(v8);
    }
    goto LABEL_5;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  v6 = objc_opt_respondsToSelector(v5, "backendTlsSettings");
  objc_release(v5);
  if ( (v6 & 1) == 0 )
  {
LABEL_5:
    v8 = 0;
    return objc_autoreleaseReturnValue(v8);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendTlsSettings](v7, "backendTlsSettings"));
  objc_release(v7);
  return objc_autoreleaseReturnValue(v8);
}