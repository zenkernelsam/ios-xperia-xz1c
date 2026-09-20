// -[DLWHeaderRewriteAction initWithType:behavior:name:value:] @ 0x1001d5f00
DLWHeaderRewriteAction *__cdecl -[DLWHeaderRewriteAction initWithType:behavior:name:value:](
        DLWHeaderRewriteAction *self,
        SEL a2,
        signed __int64 a3,
        signed __int64 a4,
        id a5,
        id a6)
{
  id v10; // x19
  id v11; // x20
  DLWHeaderRewriteAction *v12; // x0
  DLWHeaderRewriteAction *v13; // x22
  objc_super v15; // [xsp+0h] [xbp-40h] BYREF

  v10 = objc_retain(a5);
  v11 = objc_retain(a6);
  v15.receiver = self;
  v15.super_class = (Class)&OBJC_CLASS___DLWHeaderRewriteAction;
  v12 = -[DLWHTTPRewriteAction initWithType:](&v15, "initWithType:", a3);
  v13 = v12;
  if ( v12 )
  {
    -[DLWHTTPRewriteAction setActionType:](v12, "setActionType:", 0);
    -[DLWHeaderRewriteAction setBehavior:](v13, "setBehavior:", a4);
    -[DLWHeaderRewriteAction setName:](v13, "setName:", v10);
    -[DLWHeaderRewriteAction setValue:](v13, "setValue:", v11);
  }
  objc_release(v11);
  objc_release(v10);
  return v13;
}
