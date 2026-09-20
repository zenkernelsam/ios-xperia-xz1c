// +[NSURL dlw_URLWithString:] @ 0x1001256e8
id __cdecl +[NSURL dlw_URLWithString:](id a1, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  void *v5; // x21
  void *v6; // x20
  void *v7; // x21

  v3 = objc_retain(a3);
  if ( !v3 )
    goto LABEL_7;
  v4 = v3;
  if ( !(unsigned int)objc_msgSend(v3, "canBeConvertedToEncoding:", 1) )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "escapedURLString"));
    objc_release(v4);
    if ( v7 )
    {
      v6 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSURL), "initWithString:", v7);
      v4 = v7;
      goto LABEL_6;
    }
LABEL_7:
    v6 = 0;
    return objc_autoreleaseReturnValue(v6);
  }
  v5 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSURL), "initWithString:", v4);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "dlw_githubRawURL"));
  objc_release(v5);
LABEL_6:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
