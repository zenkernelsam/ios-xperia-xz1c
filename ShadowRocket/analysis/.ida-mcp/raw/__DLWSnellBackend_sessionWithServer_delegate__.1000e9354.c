// +[DLWSnellBackend sessionWithServer:delegate:] @ 0x1000e9354 size=0x7c
id __cdecl +[DLWSnellBackend sessionWithServer:delegate:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x21
  id v6; // x19
  DLWSnellBackend *v7; // x20

  v5 = objc_retain(a4);
  v6 = objc_retain(a3);
  v7 = -[DLWBackend initWithServer:delegate:](
         objc_alloc(&OBJC_CLASS___DLWSnellBackend),
         "initWithServer:delegate:",
         v6,
         v5);
  objc_release(v5);
  objc_release(v6);
  -[DLWSnellBackend setMux:](v7, "setMux:", 1);
  return objc_autoreleaseReturnValue(v7);
}