// -[DLWHTTP2StreamContext init] @ 0x1000f07c4
DLWHTTP2StreamContext *__cdecl -[DLWHTTP2StreamContext init](DLWHTTP2StreamContext *self, SEL a2)
{
  DLWHTTP2StreamContext *v2; // x19
  NSMutableData *v3; // x0
  NSMutableData *requestBody; // x8
  NSMutableData *v5; // x0
  NSMutableData *responseBody; // x8
  unsigned __int64 v7; // x8
  NSNumber *v8; // x0
  NSNumber *uuid; // x8
  objc_super v11; // [xsp+0h] [xbp-20h] BYREF

  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWHTTP2StreamContext;
  v2 = -[DLWHTTP2StreamContext init](&v11, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    requestBody = v2->_requestBody;
    v2->_requestBody = v3;
    objc_release(requestBody);
    v5 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    responseBody = v2->_responseBody;
    v2->_responseBody = v5;
    objc_release(responseBody);
    do
      v7 = __ldxr((unsigned __int64 *)&qword_100801658);
    while ( __stxr(v7 + 1, (unsigned __int64 *)&qword_100801658) );
    v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:", v7 - 1));
    uuid = v2->_uuid;
    v2->_uuid = v8;
    objc_release(uuid);
  }
  return v2;
}
