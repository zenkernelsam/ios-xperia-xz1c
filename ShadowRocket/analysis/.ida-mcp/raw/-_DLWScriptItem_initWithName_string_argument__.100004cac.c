// -[DLWScriptItem initWithName:string:argument:] @ 0x100004cac
DLWScriptItem *__cdecl -[DLWScriptItem initWithName:string:argument:](DLWScriptItem *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x22
  DLWScriptItem *v11; // x0
  DLWScriptItem *v12; // x21
  id v13; // x23

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v11 = -[DLWScriptItem init](self, "init");
  v12 = v11;
  if ( v11 )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem parseString:name:argument:](v11, "parseString:name:argument:", v9, v8, v10));
    -[DLWScriptItem setKv:](v12, "setKv:", v13);
    objc_release(v13);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v12;
}
