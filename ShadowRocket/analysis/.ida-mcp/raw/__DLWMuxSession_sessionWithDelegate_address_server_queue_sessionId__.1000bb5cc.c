// +[DLWMuxSession sessionWithDelegate:address:server:queue:sessionId:] @ 0x1000bb5cc size=0xc8
DLWMuxSession *__cdecl +[DLWMuxSession sessionWithDelegate:address:server:queue:sessionId:](
        id a1,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v11; // x23
  id v12; // x19
  id v13; // x20
  id v14; // x21
  id v15; // x22
  void *v16; // x24

  v11 = objc_retain(a7);
  v12 = objc_retain(a6);
  v13 = objc_retain(a5);
  v14 = objc_retain(a4);
  v15 = objc_retain(a3);
  v16 = objc_msgSend(
          objc_alloc((Class)objc_msgSend(v13, "sessionClass")),
          "initWithDelegate:address:server:queue:sessionId:",
          v15,
          v14,
          v13,
          v12,
          v11);
  objc_release(v11);
  objc_release(v12);
  objc_release(v13);
  objc_release(v14);
  objc_release(v15);
  return (DLWMuxSession *)objc_autoreleaseReturnValue(v16);
}