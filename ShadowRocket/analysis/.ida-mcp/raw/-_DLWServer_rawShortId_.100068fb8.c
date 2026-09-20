// -[DLWServer rawShortId] @ 0x100068fb8
id __cdecl -[DLWServer rawShortId](DLWServer *self, SEL a2)
{
  NSNumber *raw_short_id; // x0
  NSNumber *v4; // x0
  NSNumber *v5; // x20

  if ( -[NSString length](self->_shortId, "length") )
  {
    raw_short_id = self->_raw_short_id;
    if ( !raw_short_id )
    {
      os_unfair_lock_lock(&self->_lock);
      v5 = (NSNumber *)objc_retainAutoreleasedReturnValue(-[DLWServer parseRawShortId](self, "parseRawShortId"));
      os_unfair_lock_unlock(&self->_lock);
      return objc_autoreleaseReturnValue(v5);
    }
    v4 = objc_retain(raw_short_id);
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
  }
  v5 = v4;
  return objc_autoreleaseReturnValue(v5);
}
