// -[DLWLogFileReader setReadabilityHandler:] @ 0x100171998
void __cdecl -[DLWLogFileReader setReadabilityHandler:](DLWLogFileReader *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x0
  id readabilityHandler; // x8
  NSFileHandle *fileHandle; // x20
  id v8; // x0
  id v9; // x0
  _QWORD v10[4]; // [xsp+0h] [xbp-50h] BYREF
  id v11; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  objc_initWeak(&location, self);
  if ( self->_fileHandle )
  {
    if ( v4 )
    {
      v5 = objc_msgSend(v4, "copy");
      readabilityHandler = self->_readabilityHandler;
      self->_readabilityHandler = v5;
      objc_release(readabilityHandler);
      fileHandle = self->_fileHandle;
      v10[0] = _NSConcreteStackBlock;
      v10[1] = 3254779904LL;
      v10[2] = sub_100171AB4;
      v10[3] = &unk_10071CE60;
      objc_copyWeak(&v11, &location);
      -[NSFileHandle setReadabilityHandler:](fileHandle, "setReadabilityHandler:", v10);
      objc_destroyWeak(&v11);
    }
    else
    {
      v9 = self->_readabilityHandler;
      self->_readabilityHandler = 0;
      objc_release(v9);
      -[NSFileHandle setReadabilityHandler:](self->_fileHandle, "setReadabilityHandler:", 0);
    }
  }
  else
  {
    v8 = self->_readabilityHandler;
    self->_readabilityHandler = 0;
    objc_release(v8);
  }
  objc_destroyWeak(&location);
  objc_release(v4);
}
