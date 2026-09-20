// -[DLWAmneziaWGJunkGenerator nameIndexWithError:] @ 0x100153b64
signed __int64 __cdecl -[DLWAmneziaWGJunkGenerator nameIndexWithError:](
        DLWAmneziaWGJunkGenerator *self,
        SEL a2,
        id *a3)
{
  int v3; // w19
  int v5; // w3
  int v6; // w4
  int v7; // w5
  int v8; // w6
  int v9; // w7
  NSString *v10; // x20
  NSScanner *v11; // x22
  int v12; // w3
  int v13; // w4
  int v14; // w5
  int v15; // w6
  int v16; // w7
  signed __int64 v17; // x19
  signed __int64 v19; // [xsp+8h] [xbp-28h] BYREF

  v3 = (int)a3;
  if ( (void *)-[NSString length](self->_name, "length") == (void *)2 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](self->_name, "substringWithRange:", 1, 1));
    v11 = objc_retainAutoreleasedReturnValue(+[NSScanner scannerWithString:](&OBJC_CLASS___NSScanner, "scannerWithString:", v10));
    if ( -[NSScanner scanInteger:](v11, "scanInteger:", &v19) )
    {
      v17 = v19;
    }
    else
    {
      sub_100153C48(v3, 2, CFSTR("name 2nd char should be int: %@"), v12, v13, v14, v15, v16, (char)self->_name);
      v17 = 0;
    }
    objc_release(v11);
    objc_release(v10);
  }
  else
  {
    sub_100153C48(v3, 1, CFSTR("name must be 2 characters: %@"), v5, v6, v7, v8, v9, (char)self->_name);
    return 0;
  }
  return v17;
}
