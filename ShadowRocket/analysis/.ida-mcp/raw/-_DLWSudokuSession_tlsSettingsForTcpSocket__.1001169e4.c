// -[DLWSudokuSession tlsSettingsForTcpSocket:] @ 0x1001169e4 size=0x44
id __cdecl -[DLWSudokuSession tlsSettingsForTcpSocket:](DLWSudokuSession *self, SEL a2, id a3)
{
  DLWSudokuBackend *v3; // x19
  void *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession backend](self, "backend", a3));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend backendTlsSettings](v3, "backendTlsSettings"));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}