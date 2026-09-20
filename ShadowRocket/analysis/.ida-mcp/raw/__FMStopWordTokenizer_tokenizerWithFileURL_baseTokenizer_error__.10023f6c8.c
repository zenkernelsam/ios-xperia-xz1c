// +[FMStopWordTokenizer tokenizerWithFileURL:baseTokenizer:error:] @ 0x10023f6c8
id __cdecl +[FMStopWordTokenizer tokenizerWithFileURL:baseTokenizer:error:](id a1, SEL a2, id a3, id a4, id *a5)
{
  id v8; // x19
  NSString *v9; // x20
  NSArray *v10; // x21
  id v11; // x22
  NSSet *v12; // x23
  void *v13; // x22

  v8 = objc_retain(a4);
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithContentsOfURL:encoding:error:](
           &OBJC_CLASS___NSString,
           "stringWithContentsOfURL:encoding:error:",
           a3,
           4,
           a5));
  v10 = objc_retainAutoreleasedReturnValue(-[NSString componentsSeparatedByString:](v9, "componentsSeparatedByString:", CFSTR("\n")));
  if ( v9 )
  {
    v11 = objc_alloc((Class)a1);
    v12 = objc_retainAutoreleasedReturnValue(+[NSSet setWithArray:](&OBJC_CLASS___NSSet, "setWithArray:", v10));
    v13 = objc_msgSend(v11, "initWithWords:baseTokenizer:", v12, v8);
    objc_release(v12);
  }
  else
  {
    v13 = 0;
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v13);
}
