// +[NSString bytesToAvaiSuffix:] @ 0x1001258c4
id __cdecl +[NSString bytesToAvaiSuffix:](id a1, SEL a2, signed __int64 a3)
{
  __CFString *v3; // x0
  unsigned __int64 v4; // x22
  __CFString *v5; // x20
  NSString *v6; // x19
  NSArray *v7; // x0
  __CFString *v8; // x20
  NSArray *v9; // x21
  double v10; // d8
  int v11; // w22
  long double v12; // d8
  id v13; // x22
  const __CFString *v15; // [xsp+18h] [xbp-68h] BYREF
  const __CFString *v16; // [xsp+20h] [xbp-60h]
  const __CFString *v17; // [xsp+28h] [xbp-58h]
  const __CFString *v18; // [xsp+30h] [xbp-50h]
  const __CFString *v19; // [xsp+38h] [xbp-48h]
  const __CFString *v20; // [xsp+40h] [xbp-40h]

  if ( a3 >= 0 )
    v3 = &stru_100735290;
  else
    v3 = CFSTR("-");
  if ( a3 >= 0 )
    v4 = a3;
  else
    v4 = -a3;
  if ( v4 > 0x3E7 )
  {
    v15 = CFSTR("K");
    v16 = CFSTR("M");
    v17 = CFSTR("G");
    v18 = CFSTR("T");
    v19 = CFSTR("P");
    v20 = CFSTR("E");
    v8 = objc_retain(v3);
    v9 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v15, 6));
    v10 = (double)v4;
    v11 = (int)(log10((double)v4) / 3.0);
    v12 = v10 / pow(1000.0, (double)v11);
    v13 = objc_retainAutoreleasedReturnValue(-[NSArray objectAtIndex:](v9, "objectAtIndex:", v11 - 1));
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("%@%.1f%@"),
             v8,
             *(_QWORD *)&v12,
             v13,
             v15,
             v16,
             v17,
             v18,
             v19,
             v20));
    objc_release(v8);
    objc_release(v13);
    v7 = v9;
  }
  else
  {
    v5 = objc_retain(v3);
    v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@%lld"), v5, v4));
    v7 = (NSArray *)v5;
  }
  objc_release(v7);
  return objc_autoreleaseReturnValue(v6);
}
