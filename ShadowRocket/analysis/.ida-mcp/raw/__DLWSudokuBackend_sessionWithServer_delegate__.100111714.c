// +[DLWSudokuBackend sessionWithServer:delegate:] @ 0x100111714 size=0x78
id __cdecl +[DLWSudokuBackend sessionWithServer:delegate:](id a1, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x19
  void *v8; // x20

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_msgSend(objc_alloc((Class)a1), "initWithServer:delegate:", v7, v6);
  objc_release(v6);
  objc_release(v7);
  objc_msgSend(v8, "setMode:", 1);
  return objc_autoreleaseReturnValue(v8);
}