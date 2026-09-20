// -[DLWMkcpConnection writeSegment:] @ 0x10044d638
void __cdecl -[DLWMkcpConnection writeSegment:](DLWMkcpConnection *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x20
  DLWMkcpConfig *v6; // x22
  DLWMkcpCrypt *v7; // x23
  DLWMkcpConfig *v8; // x22
  DLWMkcpObfs *v9; // x23
  DLWMkcpConfig *v10; // x22
  DLWMkcpObfs *v11; // x23
  ssize_t v12; // x0
  id v13; // x22
  DLWMkcpConnectionDelegate *v14; // x23

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSMutableData dataWithCapacity:](
           &OBJC_CLASS___NSMutableData,
           "dataWithCapacity:",
           (char *)objc_msgSend(v4, "byteSize") + -[DLWMkcpConnection overhead](self, "overhead")));
  objc_msgSend(v4, "setConv:", -[DLWMkcpConnection conversation](self, "conversation"));
  objc_msgSend(v4, "serialize:", v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](self, "config"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConfig security](v6, "security"));
  -[DLWMkcpCrypt seal:](v7, "seal:", v5);
  objc_release(v7);
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](self, "config"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConfig obfs](v8, "obfs"));
  objc_release(v9);
  objc_release(v8);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](self, "config"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConfig obfs](v10, "obfs"));
    -[DLWMkcpObfs serialize:](v11, "serialize:", v5);
    objc_release(v11);
    objc_release(v10);
  }
  v12 = send(
          self->socketFD,
          -[NSMutableData bytes](objc_retainAutorelease(v5), "bytes"),
          -[NSMutableData length](v5, "length"),
          0);
  if ( v12 < 0 )
  {
    v13 = objc_retainAutoreleasedReturnValue(
            -[DLWMkcpConnection errorWithErrno:reason:](
              self,
              "errorWithErrno:reason:",
              (unsigned int)*__error(),
              CFSTR("mkcp write error")));
    -[DLWMkcpConnection closeWithError:](self, "closeWithError:", v13);
LABEL_8:
    objc_release(v13);
    goto LABEL_9;
  }
  self->_countOfBytesSent += v12;
  if ( (unsigned int)objc_msgSend(
                       v4,
                       "isKindOfClass:",
                       +[DLWMkcpDataSegment class](&OBJC_CLASS___DLWMkcpDataSegment, "class")) )
  {
    v13 = objc_retain(v4);
    if ( (unsigned int)objc_msgSend(v13, "streamId") )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection delegate](self, "delegate"));
      -[DLWMkcpConnectionDelegate mkcpConnection:didWriteDataWithStreamId:](
        v14,
        "mkcpConnection:didWriteDataWithStreamId:",
        self,
        objc_msgSend(v13, "streamId"));
      objc_release(v14);
    }
    goto LABEL_8;
  }
LABEL_9:
  objc_release(v5);
  objc_release(v4);
}
