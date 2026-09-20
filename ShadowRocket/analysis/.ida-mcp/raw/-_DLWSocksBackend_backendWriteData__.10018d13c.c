// -[DLWSocksBackend backendWriteData:] @ 0x10018d13c size=0x64
id __cdecl -[DLWSocksBackend backendWriteData:](DLWSocksBackend *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x0
  void *v6; // x20

  v4 = objc_retain(a3);
  if ( (-[DLWBackend flags](self, "flags") & 8) != 0 )
    v5 = objc_retainAutoreleasedReturnValue(-[DLWSocksBackend socksPacketWithData:](self, "socksPacketWithData:", v4));
  else
    v5 = objc_retain(v4);
  v6 = v5;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}