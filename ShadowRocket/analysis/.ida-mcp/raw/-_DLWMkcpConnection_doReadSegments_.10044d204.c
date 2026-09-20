// -[DLWMkcpConnection doReadSegments] @ 0x10044d204
void __cdecl -[DLWMkcpConnection doReadSegments](DLWMkcpConnection *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSUInteger v4; // x21
  NSMutableData *v5; // x20
  NSMutableArray *v6; // x20
  char v7; // w26
  _BYTE *v8; // x22
  int socketFD; // w21
  NSMutableData *v10; // x23
  void *v11; // x24
  NSMutableData *v12; // x25
  ssize_t v13; // x21
  char *v14; // x2
  NSMutableData *v15; // x22
  DLWMkcpConfig *v16; // x21
  DLWMkcpObfs *v17; // x22
  NSMutableData *v18; // x21
  DLWMkcpConfig *v19; // x22
  DLWMkcpObfs *v20; // x23
  DLWMkcpConfig *v21; // x21
  DLWMkcpCrypt *v22; // x22
  NSMutableData *v23; // x23
  unsigned int v24; // w24
  NSMutableData *v25; // x22
  DLWMkcpSegment *v26; // x21
  void *v27; // x22
  unsigned int v28; // w23
  NSMutableData *v29; // x23
  void *v30; // x24
  NSMutableData *v31; // x0
  NSMutableData *v32; // x23
  NSMutableData *v33; // x21
  id v34; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
  v4 = -[NSMutableData length](v3, "length");
  objc_release(v3);
  if ( v4 <= 0x7FF )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
    -[NSMutableData setLength:](v5, "setLength:", 2048);
    objc_release(v5);
  }
  v6 = +[NSMutableArray new](&OBJC_CLASS___NSMutableArray, "new");
  v7 = 0;
  v8 = 0;
  while ( 1 )
  {
    socketFD = self->socketFD;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
    v11 = -[NSMutableData mutableBytes](objc_retainAutorelease(v10), "mutableBytes");
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
    v13 = recv(socketFD, &v8[(_QWORD)v11], (_BYTE *)-[NSMutableData length](v12, "length") - v8, 0);
    objc_release(v12);
    objc_release(v10);
    if ( v13 <= 0 )
      break;
    self->_countOfBytesReceived += v13;
    if ( -[DLWMkcpConnection bytesAvailable](self, "bytesAvailable") <= v13 )
    {
      v14 = 0;
      v7 = 1;
    }
    else
    {
      v14 = (char *)-[DLWMkcpConnection bytesAvailable](self, "bytesAvailable") - v13;
    }
    -[DLWMkcpConnection setBytesAvailable:](self, "setBytesAvailable:", v14);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
    -[NSMutableData setLength:](v15, "setLength:", v13);
    objc_release(v15);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](self, "config"));
    v17 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConfig obfs](v16, "obfs"));
    objc_release(v17);
    objc_release(v16);
    if ( v17 )
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](self, "config"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConfig obfs](v19, "obfs"));
      -[NSMutableData replaceBytesInRange:withBytes:length:](
        v18,
        "replaceBytesInRange:withBytes:length:",
        0,
        -[DLWMkcpObfs size](v20, "size"),
        0,
        0);
      objc_release(v20);
      objc_release(v19);
      objc_release(v18);
    }
    v21 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](self, "config"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConfig security](v21, "security"));
    v23 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
    v24 = -[DLWMkcpCrypt open:](v22, "open:", v23);
    objc_release(v23);
    objc_release(v22);
    objc_release(v21);
    if ( v24 )
    {
      while ( 1 )
      {
        v25 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
        v26 = objc_retainAutoreleasedReturnValue(+[DLWMkcpSegment segmentWithData:](&OBJC_CLASS___DLWMkcpSegment, "segmentWithData:", v25));
        objc_release(v25);
        if ( !v26 )
        {
          v33 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
          v8 = -[NSMutableData length](v33, "length");
          objc_release(v33);
          v26 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
          -[DLWMkcpSegment increaseLengthBy:](v26, "increaseLengthBy:", 2048);
          goto LABEL_18;
        }
        v27 = -[DLWMkcpSegment byteSize](v26, "byteSize");
        v28 = -[DLWMkcpSegment conv](v26, "conv");
        if ( v28 == -[DLWMkcpConnection conversation](self, "conversation") )
          -[NSMutableArray addObject:](v6, "addObject:", v26);
        v29 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
        v30 = -[NSMutableData length](v29, "length");
        objc_release(v29);
        v31 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection buffer](self, "buffer"));
        v32 = v31;
        if ( v27 == v30 )
          break;
        -[NSMutableData replaceBytesInRange:withBytes:length:](
          v31,
          "replaceBytesInRange:withBytes:length:",
          0,
          v27,
          0,
          0);
        objc_release(v32);
        objc_release(v26);
      }
      -[NSMutableData setLength:](v31, "setLength:", 2048);
      objc_release(v32);
      v8 = 0;
LABEL_18:
      objc_release(v26);
      if ( -[DLWMkcpConnection bytesAvailable](self, "bytesAvailable") )
        continue;
    }
    goto LABEL_23;
  }
  if ( *__error() == 35 )
  {
    v7 = 1;
  }
  else
  {
    v34 = objc_retainAutoreleasedReturnValue(
            -[DLWMkcpConnection errorWithErrno:reason:](
              self,
              "errorWithErrno:reason:",
              (unsigned int)*__error(),
              CFSTR("mkcp recv data")));
    -[DLWMkcpConnection closeWithError:](self, "closeWithError:", v34);
    objc_release(v34);
  }
LABEL_23:
  if ( -[NSMutableArray count](v6, "count") )
    -[DLWMkcpConnection inputSegments:](self, "inputSegments:", v6);
  if ( (v7 & 1) != 0 )
    -[DLWMkcpConnection resumeSource](self, "resumeSource");
  objc_release(v6);
}
