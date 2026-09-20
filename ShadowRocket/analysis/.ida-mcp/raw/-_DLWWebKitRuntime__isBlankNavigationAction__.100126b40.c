// -[DLWWebKitRuntime _isBlankNavigationAction:] @ 0x100126b40
bool __cdecl -[DLWWebKitRuntime _isBlankNavigationAction:](DLWWebKitRuntime *self, SEL a2, id a3)
{
  void *v3; // x20
  void *v4; // x19
  void *v5; // x20
  unsigned __int8 v6; // w21
  unsigned __int8 v7; // w22
  void *v8; // x20
  void *v9; // x21
  void *v10; // x23

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "request"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "URL"));
  objc_release(v3);
  if ( v4
    && (v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "absoluteString")),
        v6 = (unsigned __int8)objc_msgSend(v5, "isEqualToString:", CFSTR("about:blank")),
        objc_release(v5),
        (v6 & 1) == 0) )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "scheme"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "lowercaseString"));
    if ( (unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR("about")) )
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "resourceSpecifier"));
      v7 = (unsigned __int8)objc_msgSend(v10, "isEqualToString:", CFSTR("blank"));
      objc_release(v10);
    }
    else
    {
      v7 = 0;
    }
    objc_release(v9);
    objc_release(v8);
  }
  else
  {
    v7 = 1;
  }
  objc_release(v4);
  return v7;
}
