// -[NSString dlw_componentsSeparatedByCharactersInSet:] @ 0x10018cdec
id __cdecl -[NSString dlw_componentsSeparatedByCharactersInSet:](NSString *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20
  NSScanner *v6; // x21
  id v7; // x22
  void *v8; // x23
  unsigned int v9; // w24
  void *v10; // x22
  id v12; // [xsp+8h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSScanner scannerWithString:](&OBJC_CLASS___NSScanner, "scannerWithString:", self));
  if ( !-[NSScanner isAtEnd](v6, "isAtEnd") )
  {
    v7 = 0;
    do
    {
      v8 = v7;
      v12 = v7;
      v9 = -[NSScanner scanUpToCharactersFromSet:intoString:](v6, "scanUpToCharactersFromSet:intoString:", v4, &v12);
      v7 = objc_retain(v12);
      objc_release(v8);
      if ( v9 )
        objc_msgSend(v5, "addObject:", v7);
      -[NSScanner scanCharactersFromSet:intoString:](v6, "scanCharactersFromSet:intoString:", v4, 0);
    }
    while ( !-[NSScanner isAtEnd](v6, "isAtEnd") );
    objc_release(v7);
  }
  v10 = objc_msgSend(v5, "copy");
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v10);
}
