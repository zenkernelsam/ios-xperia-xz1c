// -[DLWScriptItem initWithName:string:] @ 0x100004d64
DLWScriptItem *__cdecl -[DLWScriptItem initWithName:string:](DLWScriptItem *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWScriptItem *v8; // x0
  DLWScriptItem *v9; // x20
  id v10; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = -[DLWScriptItem init](self, "init");
  v9 = v8;
  if ( v8 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem parseString:name:argument:](v8, "parseString:name:argument:", v7, v6, 0));
    -[DLWScriptItem setKv:](v9, "setKv:", v10);
    objc_release(v10);
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}
