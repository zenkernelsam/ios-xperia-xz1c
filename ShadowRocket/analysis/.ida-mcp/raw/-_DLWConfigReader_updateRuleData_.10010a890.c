// -[DLWConfigReader updateRuleData] @ 0x10010a890
void __cdecl -[DLWConfigReader updateRuleData](DLWConfigReader *self, SEL a2)
{
  id v3; // x19
  void *v4; // x21
  id v5; // x22
  void *v6; // x23
  void *v7; // x20
  NSFileManager *v8; // x21
  NSDate *v9; // x22
  NSDictionary *v10; // x23
  NSFileAttributeKey v11; // [xsp+8h] [xbp-48h] BYREF
  NSDate *v12; // [xsp+10h] [xbp-40h] BYREF

  v3 = objc_retainAutoreleasedReturnValue((id)sub_100161974(self, a2));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "path"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader name](self, "name"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "stringByAppendingString:", CFSTR(".rule")));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByAppendingPathComponent:", v6));
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  v8 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v11 = NSFileModificationDate;
  v9 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
  v12 = v9;
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            &v12,
            &v11,
            1));
  -[NSFileManager setAttributes:ofItemAtPath:error:](v8, "setAttributes:ofItemAtPath:error:", v10, v7, 0);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  objc_release(v3);
}
