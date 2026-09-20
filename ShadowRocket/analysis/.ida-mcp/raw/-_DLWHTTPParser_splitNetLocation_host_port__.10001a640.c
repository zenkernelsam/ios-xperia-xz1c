// -[DLWHTTPParser splitNetLocation:host:port:] @ 0x10001a640
unsigned int __cdecl -[DLWHTTPParser splitNetLocation:host:port:](
        DLWHTTPParser *self,
        SEL a2,
        id a3,
        id *a4,
        unsigned __int16 *a5)
{
  id v7; // x19
  unsigned __int64 v8; // x22
  unsigned __int64 v9; // x25
  unsigned __int64 v10; // x26
  unsigned __int64 v11; // x24
  unsigned __int64 v12; // x23
  unsigned int v13; // w0
  unsigned __int64 v14; // x8
  unsigned __int64 v15; // x9
  _BOOL4 v16; // w25
  void *v17; // x23
  void *v18; // x0
  id v19; // x0
  void *v20; // x21
  unsigned int v21; // w0
  int v22; // w8
  unsigned int v23; // w20

  v7 = objc_retain(a3);
  if ( !objc_msgSend(v7, "length") )
  {
    v11 = 0;
    v16 = 0;
    v8 = 0;
    goto LABEL_21;
  }
  v8 = 0;
  v9 = 0;
  v10 = 0;
  v11 = 0;
  v12 = 0;
  do
  {
    v13 = (unsigned int)objc_msgSend(v7, "characterAtIndex:", v12);
    if ( v13 == 91 )
      v14 = v12;
    else
      v14 = v10;
    if ( v13 == 93 )
      v15 = v12;
    else
      v15 = v11;
    if ( v13 == 93 )
      v14 = v10;
    if ( v13 == 58 )
    {
      ++v9;
      v8 = v12;
    }
    else
    {
      v11 = v15;
      v10 = v14;
    }
    ++v12;
  }
  while ( v12 < (unsigned __int64)objc_msgSend(v7, "length") );
  v16 = v9 > 1;
  if ( v8 <= v11 )
  {
    if ( v11 > v10 )
    {
      v19 = objc_autorelease(objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "substringWithRange:", v10 + 1, v11 + ~v10)));
      goto LABEL_22;
    }
LABEL_21:
    v19 = objc_retainAutorelease(v7);
LABEL_22:
    *a4 = v19;
    if ( !v8 )
      goto LABEL_29;
    goto LABEL_26;
  }
  v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "substringFromIndex:", v8 + 1));
  *a5 = (unsigned __int16)objc_msgSend(v17, "intValue");
  if ( v11 <= v10 )
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "substringToIndex:", v8));
  else
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "substringWithRange:", v10 + 1, v11 + ~v10));
  *a4 = objc_autorelease(v18);
  objc_release(v17);
LABEL_26:
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "substringFromIndex:", v8));
  v21 = (unsigned int)objc_msgSend(v20, "intValue");
  if ( v21 - 1 <= 0xFFFFD )
    *a5 = v21;
  objc_release(v20);
LABEL_29:
  if ( v11 )
    v22 = 2;
  else
    v22 = 3;
  if ( v16 )
    v23 = v22;
  else
    v23 = 0;
  objc_release(v7);
  return v23;
}
