// -[DLWChainSocket tlsSettingsForTcpSocket:] @ 0x10008593c size=0x80
id __cdecl -[DLWChainSocket tlsSettingsForTcpSocket:](DLWChainSocket *self, SEL a2, id a3)
{
  DLWChainTransport *v4; // x20
  unsigned int v5; // w21
  DLWChainTransport *v6; // x20
  id v7; // x19

  v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport", a3));
  v5 = -[DLWChainTransport isActive](v4, "isActive");
  objc_release(v4);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport tlsSettings](v6, "tlsSettings"));
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  return objc_autoreleaseReturnValue(v7);
}