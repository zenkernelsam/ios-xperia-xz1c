// +[DLWMieruTrafficPattern patternWithEncodedString:] @ 0x1000c4520
DLWMieruTrafficPattern *__cdecl +[DLWMieruTrafficPattern patternWithEncodedString:](id a1, SEL a2, id a3)
{
  void *v4; // x19
  id v5; // x20
  id v6; // x21

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "decodeTrafficPatternData:", a3));
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_alloc_init((Class)a1);
    if ( (unsigned int)objc_msgSend(v5, "parseTrafficPatternData:", v4) )
      v6 = objc_retain(v5);
    else
      v6 = 0;
    objc_release(v5);
  }
  else
  {
    v6 = 0;
  }
  objc_release(v4);
  return (DLWMieruTrafficPattern *)objc_autoreleaseReturnValue(v6);
}
