// -[DLWLogicalRule parseResolved] @ 0x100172844
id __cdecl -[DLWLogicalRule parseResolved](DLWLogicalRule *self, SEL a2)
{
  id v3; // x19
  char *v4; // x0
  id v5; // x20
  char *v6; // x21
  void *v7; // x23
  void *v8; // x22
  void *v9; // x21

  -[DLWLogicalRule setResolved:](self, "setResolved:", 1);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule first](self, "first"));
  v4 = (char *)objc_msgSend(v3, "rangeOfString:", CFSTR(","));
  if ( v4 == (char *)0x7FFFFFFFFFFFFFFFLL )
  {
    v5 = objc_retain(v3);
  }
  else
  {
    v6 = v4;
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "substringFromIndex:", v4 + 1));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "dlw_stripSpace"));
    objc_release(v7);
    if ( !objc_msgSend(v8, "caseInsensitiveCompare:", CFSTR("no-resolve")) )
      -[DLWLogicalRule setResolved:](self, "setResolved:", 0);
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "substringToIndex:", v6));
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "dlw_stripSpace"));
    objc_release(v9);
    objc_release(v8);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
