// +[NSString bytesToAvaiUnit:] @ 0x1001257fc
id __cdecl +[NSString bytesToAvaiUnit:](id a1, SEL a2, signed __int64 a3)
{
  double v3; // d0
  NSString *v4; // x0
  __CFString *v5; // x0
  double v6; // d0

  if ( a3 < 1 )
  {
    v5 = CFSTR("0.00K");
  }
  else
  {
    if ( (unsigned __int64)a3 >> 13 > 0x7C )
    {
      v6 = (double)(unsigned __int64)a3;
      if ( (unsigned __int64)a3 >> 30 )
        v4 = +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("%.2fG"),
               v6 * 9.31322575e-10);
      else
        v4 = +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("%.1fM"),
               v6 * 0.000000953674316);
    }
    else
    {
      v3 = vcvtd_n_f64_u64(a3, 0xAu);
      if ( v3 <= 100.0 )
        v4 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%.2fK"), *(_QWORD *)&v3);
      else
        v4 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%.1fK"), *(_QWORD *)&v3);
    }
    v5 = objc_retainAutoreleasedReturnValue(v4);
  }
  return objc_autoreleaseReturnValue(v5);
}
