// +[FMResultSet resultSetWithStatement:usingParentDatabase:shouldAutoClose:] @ 0x10023e234
// local variable allocation has failed, the output may be wrong!
id __cdecl +[FMResultSet resultSetWithStatement:usingParentDatabase:shouldAutoClose:](
        id a1,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  _BOOL8 v5; // x19
  id v7; // x22
  id v8; // x20
  FMResultSet *v9; // x21

  v5 = a5;
  v7 = objc_retain(a4);
  v8 = objc_retain(a3);
  v9 = -[FMResultSet init](objc_alloc(&OBJC_CLASS___FMResultSet), "init");
  -[FMResultSet setStatement:](v9, "setStatement:", v8);
  -[FMResultSet setParentDB:](v9, "setParentDB:", v7);
  objc_release(v7);
  -[FMResultSet setShouldAutoClose:](v9, "setShouldAutoClose:", v5);
  objc_msgSend(v8, "setInUse:", 1);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v9);
}
