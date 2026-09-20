// -[DLWMieruBackend backendWriteData:] @ 0x1000c3c54 size=0x64
id __cdecl -[DLWMieruBackend backendWriteData:](DLWMieruBackend *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x0
  void *v6; // x20

  v4 = objc_retain(a3);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruBackend wrapDatagram:](self, "wrapDatagram:", v4));
  else
    v5 = objc_retain(v4);
  v6 = v5;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}