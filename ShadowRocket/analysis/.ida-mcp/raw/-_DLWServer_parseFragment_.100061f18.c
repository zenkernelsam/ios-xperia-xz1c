// -[DLWServer parseFragment] @ 0x100061f18
id __cdecl -[DLWServer parseFragment](DLWServer *self, SEL a2)
{
  DLWServerFragment *v3; // x20
  NSString *v4; // x21
  DLWServerFragment *v5; // x20
  NSDictionary *v6; // x0
  NSDictionary *fragment; // x8
  NSDictionary *v8; // x21

  if ( !-[DLWServer maybeSupportTLS](self, "maybeSupportTLS") )
    goto LABEL_5;
  v3 = objc_alloc(&OBJC_CLASS___DLWServerFragment);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer reserved](self, "reserved"));
  v5 = -[DLWServerFragment initWithString:](v3, "initWithString:", v4);
  objc_release(v4);
  if ( !-[DLWServerFragment enabled](v5, "enabled") )
  {
    objc_release(v5);
LABEL_5:
    v8 = 0;
    *((_BYTE *)&self->support + 4) = *((_BYTE *)&self->support + 4) & 0x3F | 0x40;
    return objc_autoreleaseReturnValue(v8);
  }
  v6 = (NSDictionary *)objc_retainAutoreleasedReturnValue(-[DLWServerFragment dictionary](v5, "dictionary"));
  fragment = self->_fragment;
  self->_fragment = v6;
  objc_release(fragment);
  v8 = objc_retain(self->_fragment);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
