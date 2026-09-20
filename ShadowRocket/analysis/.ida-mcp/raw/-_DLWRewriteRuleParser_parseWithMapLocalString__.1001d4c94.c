// -[DLWRewriteRuleParser parseWithMapLocalString:] @ 0x1001d4c94
id __cdecl -[DLWRewriteRuleParser parseWithMapLocalString:](DLWRewriteRuleParser *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x0
  void *v6; // x20
  NSArray *v7; // x21
  _QWORD v9[2]; // [xsp+8h] [xbp-38h] BYREF

  -[DLWRewriteRuleParser setString:](self, "setString:", a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser nextToken](self, "nextToken"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser lastToken](self, "lastToken"));
  v6 = v5;
  if ( v5 )
  {
    v9[0] = v4;
    v9[1] = v5;
    v7 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v9, 2));
  }
  else
  {
    v7 = 0;
  }
  objc_release(v6);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
