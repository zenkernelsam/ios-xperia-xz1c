// -[DLWXHTTP1Socket generateSequenceRequestWithData:] @ 0x1000c85f8
id __cdecl -[DLWXHTTP1Socket generateSequenceRequestWithData:](DLWXHTTP1Socket *self, SEL a2, id a3)
{
  id v4; // x21
  __int64 v5; // x22
  NSNumber *v6; // x20
  NSString *v7; // x22
  DLWXHTTPConfig *v8; // x20
  NSString *v9; // x23
  NSString *v10; // x24
  id v11; // x19

  v4 = objc_retain(a3);
  v5 = -[DLWXHTTP1Socket sequence](self, "sequence");
  -[DLWXHTTP1Socket setSequence:](self, "setSequence:", (unsigned int)(v5 + 1));
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v5));
  v7 = objc_retainAutoreleasedReturnValue(-[NSNumber stringValue](v6, "stringValue"));
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkHTTPMethod](v8, "uplinkHTTPMethod"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket uuid](self, "uuid"));
  v11 = objc_retainAutoreleasedReturnValue(
          -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:](
            self,
            "requestWithMethod:sessionId:sequence:body:grpcHeader:",
            v9,
            v10,
            v7,
            v4,
            0));
  objc_release(v4);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v11);
}
