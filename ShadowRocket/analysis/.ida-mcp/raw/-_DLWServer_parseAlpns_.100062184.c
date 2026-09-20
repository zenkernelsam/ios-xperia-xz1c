// -[DLWServer parseAlpns] @ 0x100062184
id __cdecl -[DLWServer parseAlpns](DLWServer *self, SEL a2)
{
  NSCharacterSet *v3; // x19
  NSArray *v4; // x0
  NSArray *alpns; // x8
  NSArray **p_alpns; // x20
  NSArray *v7; // x0
  NSArray *v8; // x8
  NSArray *v9; // x20
  NSArray *v10; // x0
  _QWORD v12[2]; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(
         +[NSCharacterSet characterSetWithCharactersInString:](
           &OBJC_CLASS___NSCharacterSet,
           "characterSetWithCharactersInString:",
           CFSTR(", \t\n\r")));
  v4 = (NSArray *)objc_retainAutoreleasedReturnValue(
                    -[NSString dlw_componentsSeparatedByCharactersInSet:](
                      self->_alpn,
                      "dlw_componentsSeparatedByCharactersInSet:",
                      v3));
  p_alpns = &self->_alpns;
  alpns = self->_alpns;
  self->_alpns = v4;
  objc_release(alpns);
  if ( !self->_alpns || !-[NSArray count](self->_alpns, "count") )
  {
    if ( -[NSString isEqualToString:](self->_type, "isEqualToString:", CFSTR("TrustTunnel")) )
    {
      v12[0] = CFSTR("h2");
      v12[1] = CFSTR("http/1.1");
      v7 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v12, 2));
      v8 = *p_alpns;
      *p_alpns = v7;
      objc_release(v8);
    }
    else
    {
      objc_storeStrong((id *)&self->_alpns, __NSArray0__);
    }
  }
  v9 = *p_alpns;
  v10 = objc_retainAutoreleaseReturnValue(v9);
  objc_release(v3);
  return v9;
}
