// _print_flags @ 0x1002451fc
void print_flags(void *a1, int a2, const char *a3, ...)
{
  id v5; // x19
  int v6; // w10
  _BYTE *v7; // x8
  _DWORD *v8; // x9
  int v9; // t1
  NSString *v10; // x20
  _BYTE v11[33]; // [xsp+17h] [xbp-49h] BYREF

  v5 = objc_retain(a1);
  v6 = bits;
  v7 = v11;
  if ( bits )
  {
    v8 = &unk_1007E8F70;
    do
    {
      if ( (v6 & a2) != 0 )
        *v7++ = *((_BYTE *)v8 - 4);
      v9 = *v8;
      v8 += 2;
      v6 = v9;
    }
    while ( v9 );
  }
  *v7 = 0;
  v10 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", a3));
  objc_msgSend(v5, "appendFormat:", v10, v11);
  objc_release(v10);
  objc_release(v5);
}
