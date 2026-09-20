// -[DLWRegexRule string] @ 0x100101c18
id __cdecl -[DLWRegexRule string](DLWRegexRule *self, SEL a2)
{
  NSString *v3; // x20
  NSString *v4; // x19
  NSString *v5; // x20
  NSString *v6; // x22
  NSString *v7; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule pattern](self, "pattern"));
  if ( v3 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule replacement](self, "replacement"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule policy](self, "policy"));
    v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@ %@ %@"), v4, v5, v6));
    objc_release(v6);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule policy](self, "policy"));
    v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@ %@"), v4, v5));
  }
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
