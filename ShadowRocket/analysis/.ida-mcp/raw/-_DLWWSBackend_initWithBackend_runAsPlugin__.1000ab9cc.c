// -[DLWWSBackend initWithBackend:runAsPlugin:] @ 0x1000ab9cc size=0xac
// local variable allocation has failed, the output may be wrong!
DLWWSBackend *__cdecl -[DLWWSBackend initWithBackend:runAsPlugin:](DLWWSBackend *self, SEL a2, id a3, bool a4)
{
  _BOOL8 v4; // x19
  id v6; // x20
  DLWWSBackend *v7; // x21
  void *v8; // x22
  void *v9; // x22

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = -[DLWWSBackend init](self, "init");
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "server"));
    -[DLWBackend setServer:](v7, "setServer:", v8);
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "delegate"));
    -[DLWBackend setDelegate:](v7, "setDelegate:", v9);
    objc_release(v9);
    -[DLWWSBackend setAsPlugin:](v7, "setAsPlugin:", v4);
  }
  objc_release(v6);
  return v7;
}