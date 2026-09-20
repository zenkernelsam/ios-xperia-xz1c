// -[DLWServer supportsRemoteECH] @ 0x100062338
bool __cdecl -[DLWServer supportsRemoteECH](DLWServer *self, SEL a2)
{
  bool v3; // w19
  id v4; // x20

  if ( -[NSString length](self->_ech, "length") < 3 )
    return 0;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer serverECH](self, "serverECH"));
  v3 = objc_msgSend(v4, "mode") == (void *)3;
  objc_release(v4);
  return v3;
}
