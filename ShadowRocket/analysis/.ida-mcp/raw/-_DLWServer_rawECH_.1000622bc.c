// -[DLWServer rawECH] @ 0x1000622bc
id __cdecl -[DLWServer rawECH](DLWServer *self, SEL a2)
{
  void *v3; // x20
  id v4; // x19

  if ( -[NSString length](self->_ech, "length") >= 0x46 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServer serverECH](self, "serverECH"));
    if ( objc_msgSend(v4, "mode") == (void *)2 )
      v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "staticConfig"));
    else
      v3 = 0;
    objc_release(v4);
  }
  else
  {
    v3 = 0;
  }
  return objc_autoreleaseReturnValue(v3);
}
