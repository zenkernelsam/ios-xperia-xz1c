// +[DLWVmessBackend sessionWithServer:delegate:] @ 0x1000ce470 size=0x90
id __cdecl +[DLWVmessBackend sessionWithServer:delegate:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  DLWVmessBackend *v7; // x0
  DLWVmessBackend *v8; // x21

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  v7 = objc_alloc_init(&OBJC_CLASS___DLWVmessBackend);
  v8 = v7;
  if ( v7 )
  {
    -[DLWBackend setServer:](v7, "setServer:", v5);
    -[DLWVmessBackend setDelegate:](v8, "setDelegate:", v6);
    -[DLWBackend setFlags:](v8, "setFlags:", -[DLWBackend flags](v8, "flags") | 0x800);
  }
  objc_release(v6);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}