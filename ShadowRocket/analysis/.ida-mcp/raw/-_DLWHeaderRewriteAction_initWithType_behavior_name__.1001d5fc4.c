// -[DLWHeaderRewriteAction initWithType:behavior:name:] @ 0x1001d5fc4
DLWHeaderRewriteAction *__cdecl -[DLWHeaderRewriteAction initWithType:behavior:name:](
        DLWHeaderRewriteAction *self,
        SEL a2,
        signed __int64 a3,
        signed __int64 a4,
        id a5)
{
  id v8; // x19
  DLWHeaderRewriteAction *v9; // x0
  DLWHeaderRewriteAction *v10; // x20
  void *v11; // x21
  objc_super v13; // [xsp+0h] [xbp-30h] BYREF

  v8 = objc_retain(a5);
  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWHeaderRewriteAction;
  v9 = -[DLWHTTPRewriteAction initWithType:](&v13, "initWithType:", a3);
  v10 = v9;
  if ( v9 )
  {
    -[DLWHTTPRewriteAction setActionType:](v9, "setActionType:", 0);
    -[DLWHeaderRewriteAction setBehavior:](v10, "setBehavior:", a4);
    -[DLWHeaderRewriteAction setName:](v10, "setName:", v8);
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "componentsSeparatedByString:", CFSTR("|")));
    -[DLWHeaderRewriteAction setNames:](v10, "setNames:", v11);
    objc_release(v11);
  }
  objc_release(v8);
  return v10;
}
