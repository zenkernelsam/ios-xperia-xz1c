// -[DLWLogicalRule prepareDomainRule] @ 0x10017294c
void __cdecl -[DLWLogicalRule prepareDomainRule](DLWLogicalRule *self, SEL a2)
{
  id v3; // x19
  char *v4; // x0
  char *v5; // x22
  void *v6; // x23
  void *v7; // x21
  void *v8; // x22
  void *v9; // x23

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule first](self, "first"));
  v4 = (char *)objc_msgSend(v3, "rangeOfString:", CFSTR(","));
  if ( v4 != (char *)0x7FFFFFFFFFFFFFFFLL )
  {
    v5 = v4;
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "substringFromIndex:", v4 + 1));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "dlw_stripSpace"));
    objc_release(v6);
    if ( !objc_msgSend(v7, "caseInsensitiveCompare:", CFSTR("extended-matching")) )
      -[DLWLogicalRule setExtendedMatching:](self, "setExtendedMatching:", 1);
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "substringToIndex:", v5));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "dlw_stripSpace"));
    -[DLWLogicalRule setArgument:](self, "setArgument:", v9);
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
  }
  objc_release(v3);
}
