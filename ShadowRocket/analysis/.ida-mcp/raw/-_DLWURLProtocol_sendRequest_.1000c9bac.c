// -[DLWURLProtocol sendRequest] @ 0x1000c9bac
void __cdecl -[DLWURLProtocol sendRequest](DLWURLProtocol *self, SEL a2)
{
  void *v3; // x21
  void *v4; // x20
  void *v5; // x21
  __CFString *v6; // x22
  __CFHTTPMessage *Request; // x20
  void *v8; // x21
  void *v9; // x22
  void *v10; // x21
  void *v11; // x22
  __CFString *v12; // x23
  void *v13; // x22
  void *v14; // x21
  void *v15; // x22
  id v16; // x0
  _BOOL4 v17; // w23
  __CFString *v18; // x22
  void *v19; // x21
  void *v20; // x22
  void *v21; // x21
  void *v22; // x22
  __int64 v23; // x3
  const __CFData *v24; // x22
  const UInt8 *BytePtr; // x20
  size_t Length; // x23
  OS_dispatch_queue *v27; // x24
  NSObject *v28; // x20
  OS_nw_connection *v29; // x19
  _QWORD completion[4]; // [xsp+10h] [xbp-10D0h] BYREF
  id v31; // [xsp+30h] [xbp-10B0h] BYREF
  _QWORD destructor[5]; // [xsp+38h] [xbp-10A8h] BYREF
  _QWORD v33[5]; // [xsp+60h] [xbp-1080h] BYREF
  id location[512]; // [xsp+88h] [xbp-1058h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "URL"));
  objc_release(v4);
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "HTTPMethod"));
  objc_release(v6);
  objc_release(v5);
  Request = CFHTTPMessageCreateRequest(kCFAllocatorDefault, v6, (CFURLRef)v4, kCFHTTPVersion1_1);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "allHTTPHeaderFields"));
  v33[0] = _NSConcreteStackBlock;
  v33[1] = 3221225472LL;
  v33[2] = sub_1000CA08C;
  v33[3] = &unk_10071AD70;
  v33[4] = Request;
  objc_msgSend(v9, "enumerateKeysAndObjectsUsingBlock:", v33);
  objc_release(v9);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "URL"));
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "host"));
  CFHTTPMessageSetHeaderFieldValue(Request, CFSTR("Host"), v12);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  CFHTTPMessageSetHeaderFieldValue(Request, CFSTR("Accept-Encoding"), CFSTR("identity"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "HTTPBody"));
  objc_release(v13);
  if ( v14 )
    goto LABEL_2;
  v19 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "HTTPBodyStream"));
  objc_release(v20);
  objc_release(v19);
  if ( !v20 )
  {
    v14 = 0;
    goto LABEL_11;
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "HTTPBodyStream"));
  objc_release(v21);
  v14 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
  objc_msgSend(v22, "open");
  if ( (unsigned int)objc_msgSend(v22, "hasBytesAvailable") )
  {
    do
    {
      v23 = (__int64)objc_msgSend(v22, "read:maxLength:", location, 4096);
      if ( v23 < 1 )
        break;
      objc_msgSend(v14, "appendBytes:length:", location, v23);
    }
    while ( ((unsigned int)objc_msgSend(v22, "hasBytesAvailable") & 1) != 0 );
  }
  objc_msgSend(v22, "close");
  objc_release(v22);
  if ( v14 )
  {
LABEL_2:
    CFHTTPMessageSetBody(Request, (CFDataRef)v14);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "valueForHTTPHeaderField:", CFSTR("Content-Length")));
    v17 = v16 == 0;
    objc_release(v16);
    objc_release(v15);
    if ( v17 )
    {
      v18 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("%lu"),
                objc_msgSend(v14, "length")));
      CFHTTPMessageSetHeaderFieldValue(Request, CFSTR("Content-Length"), v18);
      objc_release(v18);
    }
  }
LABEL_11:
  v24 = CFHTTPMessageCopySerializedMessage(Request);
  CFRelease(Request);
  BytePtr = CFDataGetBytePtr(v24);
  Length = CFDataGetLength(v24);
  v27 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol queue](self, "queue"));
  destructor[0] = _NSConcreteStackBlock;
  destructor[1] = 3221225472LL;
  destructor[2] = sub_1000CA094;
  destructor[3] = &unk_100718780;
  destructor[4] = v24;
  v28 = dispatch_data_create(BytePtr, Length, (dispatch_queue_t)v27, destructor);
  objc_release(v27);
  objc_initWeak(location, self);
  v29 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol connection](self, "connection"));
  completion[0] = _NSConcreteStackBlock;
  completion[1] = 3254779904LL;
  completion[2] = sub_1000CA09C;
  completion[3] = &unk_10071AD90;
  objc_copyWeak(&v31, location);
  nw_connection_send((nw_connection_t)v29, v28, _nw_content_context_default_message, 1, completion);
  objc_release(v29);
  objc_destroyWeak(&v31);
  objc_destroyWeak(location);
  objc_release(v28);
  objc_release(v14);
}
