// -[DLWServerManager _setupPath] @ 0x1000715e0
void __cdecl -[DLWServerManager _setupPath](DLWServerManager *self, SEL a2)
{
  id v3; // x19
  void *v4; // x21
  NSString *v5; // x0
  NSString *resourcePath; // x8
  NSString *v7; // x0
  NSString *metaPath; // x8
  NSString *v9; // x0
  NSString *statePath; // x8
  NSFileManager *v11; // x21
  unsigned __int8 v12; // w22
  NSFileManager *v13; // x21

  v3 = objc_retainAutoreleasedReturnValue((id)sub_100161974(self, a2));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "path"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByAppendingPathComponent:", CFSTR("ServerManager")));
  resourcePath = self->_resourcePath;
  self->_resourcePath = v5;
  objc_release(resourcePath);
  objc_release(v4);
  v7 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingString:](self->_resourcePath, "stringByAppendingString:", CFSTR(".meta")));
  metaPath = self->_metaPath;
  self->_metaPath = v7;
  objc_release(metaPath);
  v9 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingString:](self->_resourcePath, "stringByAppendingString:", CFSTR(".state")));
  statePath = self->_statePath;
  self->_statePath = v9;
  objc_release(statePath);
  v11 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v12 = -[NSFileManager fileExistsAtPath:](v11, "fileExistsAtPath:", self->_statePath);
  objc_release(v11);
  if ( (v12 & 1) == 0 )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    -[NSFileManager createFileAtPath:contents:attributes:](
      v13,
      "createFileAtPath:contents:attributes:",
      self->_statePath,
      0,
      0);
    objc_release(v13);
  }
  objc_release(v3);
}
