// -[DLWNetworkUsage saveToDatabase:] @ 0x100022dec
void __cdecl -[DLWNetworkUsage saveToDatabase:](DLWNetworkUsage *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x22
  FMDatabase *v6; // x20
  NSNumber *v7; // x27
  NSNumber *v8; // x26
  NSNumber *v9; // x21
  NSNumber *v10; // x22
  NSNumber *v11; // x24
  NSDate *v12; // x25
  NSNumber *v13; // x23
  const __CFString *v14; // x21
  DLWLogger *v15; // x22
  unsigned int v16; // [xsp+5Ch] [xbp-94h]
  NSNumber *v17; // [xsp+60h] [xbp-90h]
  NSNumber *v18; // [xsp+70h] [xbp-80h]
  NSNumber *v19; // [xsp+78h] [xbp-78h]
  NSNumber *v20; // [xsp+80h] [xbp-70h]
  NSNumber *v21; // [xsp+88h] [xbp-68h]
  NSString *v22; // [xsp+90h] [xbp-60h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWPathManager statisticsPath](&OBJC_CLASS___DLWPathManager, "statisticsPath"));
  v6 = objc_retainAutoreleasedReturnValue(+[FMDatabase databaseWithPath:](&OBJC_CLASS___FMDatabase, "databaseWithPath:", v5));
  objc_release(v5);
  if ( -[FMDatabase open](v6, "open") )
  {
    objc_msgSend((id)objc_opt_class(self), "createDatabase:", v6);
    v22 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("INSERT INTO statistics (wifi_bytes, wwan_bytes, reject_reqs, direct_reqs, proxy_reqs,  direct_in_bytes, proxy_in_bytes, direct_out_bytes, proxy_out_bytes, start_time, end_time) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)")));
    v19 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithLongLong:](
              &OBJC_CLASS___NSNumber,
              "numberWithLongLong:",
              (char *)objc_msgSend(v4, "wifiInBytes") + (_QWORD)objc_msgSend(v4, "wifiOutBytes")));
    v21 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithLongLong:](
              &OBJC_CLASS___NSNumber,
              "numberWithLongLong:",
              (char *)objc_msgSend(v4, "cellularInBytes") + (_QWORD)objc_msgSend(v4, "cellularOutBytes")));
    v20 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithLongLong:](
              &OBJC_CLASS___NSNumber,
              "numberWithLongLong:",
              objc_msgSend(v4, "rejectReqs")));
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithLongLong:](
              &OBJC_CLASS___NSNumber,
              "numberWithLongLong:",
              objc_msgSend(v4, "directReqs")));
    v18 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithLongLong:](
              &OBJC_CLASS___NSNumber,
              "numberWithLongLong:",
              objc_msgSend(v4, "proxyReqs")));
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSNumber numberWithLongLong:](
             &OBJC_CLASS___NSNumber,
             "numberWithLongLong:",
             objc_msgSend(v4, "directInBytes")));
    v8 = objc_retainAutoreleasedReturnValue(
           +[NSNumber numberWithLongLong:](
             &OBJC_CLASS___NSNumber,
             "numberWithLongLong:",
             objc_msgSend(v4, "proxyInBytes")));
    v9 = objc_retainAutoreleasedReturnValue(
           +[NSNumber numberWithLongLong:](
             &OBJC_CLASS___NSNumber,
             "numberWithLongLong:",
             objc_msgSend(v4, "directOutBytes")));
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithLongLong:](
              &OBJC_CLASS___NSNumber,
              "numberWithLongLong:",
              objc_msgSend(v4, "proxyOutBytes")));
    objc_msgSend(v4, "startTime");
    v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:"));
    v12 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
    -[NSDate timeIntervalSince1970](v12, "timeIntervalSince1970");
    v13 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:"));
    v16 = -[FMDatabase executeUpdate:](v6, "executeUpdate:", v22, v19, v21, v20, v17, v18, v7, v8, v9, v10, v11, v13);
    objc_release(v13);
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
    objc_release(v18);
    objc_release(v17);
    objc_release(v20);
    objc_release(v21);
    objc_release(v19);
    if ( byte_100804E10 == 1 )
    {
      if ( v16 )
        v14 = CFSTR("statistics manager insert success");
      else
        v14 = CFSTR("statistics manager insert failed");
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v15, "log:format:", 3, v14);
      objc_release(v15);
    }
    objc_release(v6);
    objc_release(v22);
    v6 = 0;
  }
  objc_release(v6);
  objc_release(v4);
}
