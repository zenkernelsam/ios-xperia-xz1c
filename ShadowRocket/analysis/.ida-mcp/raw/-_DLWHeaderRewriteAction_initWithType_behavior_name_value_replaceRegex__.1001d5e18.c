// -[DLWHeaderRewriteAction initWithType:behavior:name:value:replaceRegex:] @ 0x1001d5e18
DLWHeaderRewriteAction *__cdecl -[DLWHeaderRewriteAction initWithType:behavior:name:value:replaceRegex:](
        DLWHeaderRewriteAction *self,
        SEL a2,
        signed __int64 a3,
        signed __int64 a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  id v13; // x20
  id v14; // x21
  DLWHeaderRewriteAction *v15; // x0
  DLWHeaderRewriteAction *v16; // x23
  objc_super v18; // [xsp+0h] [xbp-40h] BYREF

  v12 = objc_retain(a5);
  v13 = objc_retain(a6);
  v14 = objc_retain(a7);
  v18.receiver = self;
  v18.super_class = (Class)&OBJC_CLASS___DLWHeaderRewriteAction;
  v15 = -[DLWHTTPRewriteAction initWithType:](&v18, "initWithType:", a3);
  v16 = v15;
  if ( v15 )
  {
    -[DLWHTTPRewriteAction setActionType:](v15, "setActionType:", 0);
    -[DLWHeaderRewriteAction setBehavior:](v16, "setBehavior:", a4);
    -[DLWHeaderRewriteAction setName:](v16, "setName:", v12);
    -[DLWHeaderRewriteAction setValue:](v16, "setValue:", v13);
    -[DLWHeaderRewriteAction setRegex:](v16, "setRegex:", v14);
  }
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v16;
}
