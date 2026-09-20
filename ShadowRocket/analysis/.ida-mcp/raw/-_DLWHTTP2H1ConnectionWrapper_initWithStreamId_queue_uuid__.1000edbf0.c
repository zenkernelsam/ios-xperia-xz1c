// -[DLWHTTP2H1ConnectionWrapper initWithStreamId:queue:uuid:] @ 0x1000edbf0
DLWHTTP2H1ConnectionWrapper *__cdecl -[DLWHTTP2H1ConnectionWrapper initWithStreamId:queue:uuid:](
        DLWHTTP2H1ConnectionWrapper *self,
        SEL a2,
        int a3,
        id a4,
        id a5)
{
  DLWHTTP2H1ConnectionWrapper *v6; // x0
  DLWHTTP2H1ConnectionWrapper *v7; // x19
  NSMutableArray *v8; // x0
  NSMutableArray *responseHeaders; // x8
  NSMutableData *v10; // x0
  NSMutableData *responseBody; // x8
  objc_super v13; // [xsp+0h] [xbp-20h] BYREF

  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWHTTP2H1ConnectionWrapper;
  v6 = -[DLWHTTP2UpstreamBase initWithQueue:uuid:](&v13, "initWithQueue:uuid:", a4, a5);
  v7 = v6;
  if ( v6 )
  {
    v6->_streamId = a3;
    v6->_isConnected = 0;
    v6->_isClosed = 0;
    v6->_isField = 0;
    v6->_isValue = 0;
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    responseHeaders = v7->_responseHeaders;
    v7->_responseHeaders = v8;
    objc_release(responseHeaders);
    v10 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    responseBody = v7->_responseBody;
    v7->_responseBody = v10;
    objc_release(responseBody);
    llhttp_init(&v7->_parser, 2, &off_10071B6A8);
    v7->_parser.data = v7;
  }
  return v7;
}
