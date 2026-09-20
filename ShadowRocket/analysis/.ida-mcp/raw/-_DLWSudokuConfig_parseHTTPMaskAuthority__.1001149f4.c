// -[DLWSudokuConfig parseHTTPMaskAuthority:] @ 0x1001149f4
void __cdecl -[DLWSudokuConfig parseHTTPMaskAuthority:](DLWSudokuConfig *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int v5; // w24
  char *v6; // x0
  char *v7; // x0
  char *v8; // x22
  char *v9; // x21
  char *v10; // x23
  char *v11; // x2
  __int64 v12; // x23
  char *v13; // x25
  char *v14; // x0
  id v15; // x22
  __int64 v16; // x26
  void *v17; // x0
  char *v18; // x0
  unsigned __int16 v19; // w25
  NSString *v20; // x26
  unsigned __int8 v21; // w27
  char *v22; // x21
  void *v23; // x21
  void *v24; // x2

  v4 = objc_retain(a3);
  -[DLWSudokuConfig setHttpMaskHost:](self, "setHttpMaskHost:", 0);
  -[DLWSudokuConfig setHttpMaskPort:](self, "setHttpMaskPort:", 0);
  -[DLWSudokuConfig setHttpMaskHasExplicitPort:](self, "setHttpMaskHasExplicitPort:", 0);
  if ( !objc_msgSend(v4, "length") )
    goto LABEL_24;
  v5 = (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("["));
  v6 = (char *)objc_msgSend(v4, "length");
  if ( v5 )
  {
    v7 = (char *)objc_msgSend(v4, "rangeOfString:", CFSTR("]"));
    if ( v7 == (char *)0x7FFFFFFFFFFFFFFFLL )
      goto LABEL_24;
    v8 = v7;
    v9 = v7 - 1;
    v10 = v7 + 1;
    if ( v7 + 1 < objc_msgSend(v4, "length") && (unsigned int)objc_msgSend(v4, "characterAtIndex:", v10) == 58 )
    {
      v11 = v8 + 2;
      v12 = 1;
      goto LABEL_10;
    }
    v16 = 0;
    v19 = 0;
    v15 = 0;
    v12 = 1;
  }
  else
  {
    v9 = v6;
    v13 = (char *)objc_msgSend(v4, "rangeOfString:", CFSTR(":"));
    v14 = (char *)objc_msgSend(v4, "rangeOfString:options:", CFSTR(":"), 4);
    v15 = 0;
    v16 = 0;
    if ( v13 != (char *)0x7FFFFFFFFFFFFFFFLL && v13 == v14 )
    {
      v12 = 0;
      v11 = v13 + 1;
LABEL_10:
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringFromIndex:", v11));
      if ( v17 )
      {
        v15 = objc_retain(v17);
        v18 = (char *)objc_msgSend(v15, "integerValue");
        if ( (unsigned __int64)(v18 - 1) <= 0xFFFE
          && (v19 = (unsigned __int16)v18,
              v20 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%ld"), v18)),
              v21 = (unsigned __int8)objc_msgSend(v15, "isEqualToString:", v20),
              objc_release(v20),
              (v21 & 1) != 0) )
        {
          objc_release(v15);
          if ( (v5 & 1) == 0 )
          {
            v22 = (char *)objc_msgSend(v4, "length");
            v9 = &v22[~(unsigned __int64)objc_msgSend(v15, "length")];
          }
          v16 = 1;
        }
        else
        {
          objc_release(v15);
          v16 = 0;
          v19 = 0;
        }
      }
      else
      {
        v16 = 0;
        v19 = 0;
        v15 = 0;
      }
      goto LABEL_20;
    }
    v19 = 0;
    v12 = 0;
  }
LABEL_20:
  v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringWithRange:", v12, v9));
  if ( objc_msgSend(v23, "length") )
    v24 = v23;
  else
    v24 = 0;
  -[DLWSudokuConfig setHttpMaskHost:](self, "setHttpMaskHost:", v24);
  -[DLWSudokuConfig setHttpMaskPort:](self, "setHttpMaskPort:", v19);
  -[DLWSudokuConfig setHttpMaskHasExplicitPort:](self, "setHttpMaskHasExplicitPort:", v16);
  objc_release(v23);
  objc_release(v15);
LABEL_24:
  objc_release(v4);
}
