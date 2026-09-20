// -[DLWWSBackend initWithServer:delegate:usingTLS:] @ 0x1000ab88c size=0x94
// local variable allocation has failed, the output may be wrong!
DLWWSBackend *__cdecl -[DLWWSBackend initWithServer:delegate:usingTLS:](
        DLWWSBackend *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  _BOOL8 v5; // x20
  id v8; // x19
  id v9; // x22
  DLWWSBackend *v10; // x0
  DLWWSBackend *v11; // x21

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = -[DLWWSBackend init](self, "init");
  v11 = v10;
  if ( v10 )
  {
    -[DLWBackend setServer:](v10, "setServer:", v8);
    -[DLWBackend setDelegate:](v11, "setDelegate:", v9);
    -[DLWWSBackend setUsingTLS:](v11, "setUsingTLS:", v5);
  }
  objc_release(v9);
  objc_release(v8);
  return v11;
}