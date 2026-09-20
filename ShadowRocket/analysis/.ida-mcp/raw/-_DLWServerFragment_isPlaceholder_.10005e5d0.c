// -[DLWServerFragment isPlaceholder] @ 0x10005e5d0
bool __cdecl -[DLWServerFragment isPlaceholder](DLWServerFragment *self, SEL a2)
{
  NSString *v2; // x19
  unsigned __int8 v3; // w20

  if ( self->_enabled
    || self->_lengthMin != 40
    || self->_lengthMax != 60
    || self->_intervalMin != 30
    || self->_intervalMax != 50 )
  {
    return 0;
  }
  v2 = objc_retainAutoreleasedReturnValue(-[DLWServerFragment packets](self, "packets"));
  v3 = -[NSString isEqualToString:](v2, "isEqualToString:", CFSTR("tlshello"));
  objc_release(v2);
  return v3;
}
