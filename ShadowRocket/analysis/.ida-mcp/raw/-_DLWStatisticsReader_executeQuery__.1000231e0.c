// -[DLWStatisticsReader executeQuery:] @ 0x1000231e0
id __cdecl -[DLWStatisticsReader executeQuery:](DLWStatisticsReader *self, SEL a2, id a3)
{
  id v3; // x19
  id v4; // x21
  FMDatabase *v5; // x20
  void *v6; // x22
  id v7; // x21
  NSMutableArray *v8; // x22
  NSDictionary *v9; // x23
  void *v10; // x26
  NSNumber *v11; // x27
  NSNumber *v12; // x27
  id v13; // x27
  id v14; // x26
  NSArray *v15; // x24
  _QWORD v17[4]; // [xsp+18h] [xbp-158h] BYREF
  id v18; // [xsp+38h] [xbp-138h]
  id v19; // [xsp+40h] [xbp-130h]
  char *v20; // [xsp+48h] [xbp-128h]
  _QWORD v21[11]; // [xsp+50h] [xbp-120h] BYREF
  _QWORD v22[11]; // [xsp+A8h] [xbp-C8h] BYREF
  char v23; // [xsp+180h] [xbp+10h] BYREF

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[DLWPathManager statisticsPath](&OBJC_CLASS___DLWPathManager, "statisticsPath"));
  v5 = objc_retainAutoreleasedReturnValue(+[FMDatabase databaseWithPath:](&OBJC_CLASS___FMDatabase, "databaseWithPath:", v4));
  objc_release(v4);
  if ( -[FMDatabase open](v5, "open") )
  {
    v20 = &v23;
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("SELECT * FROM statistics "), "stringByAppendingString:", v3));
    v7 = objc_retainAutoreleasedReturnValue(-[FMDatabase executeQuery:withVAList:](v5, "executeQuery:withVAList:", v6, &v23));
    objc_release(v6);
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 20));
    v21[0] = CFSTR("wifi_bytes");
    v21[1] = CFSTR("wwan_bytes");
    v22[0] = CFSTR("wifiInBytes");
    v22[1] = CFSTR("cellularInBytes");
    v21[2] = CFSTR("reject_reqs");
    v21[3] = CFSTR("direct_reqs");
    v22[2] = CFSTR("rejectReqs");
    v22[3] = CFSTR("directReqs");
    v21[4] = CFSTR("proxy_reqs");
    v21[5] = CFSTR("direct_in_bytes");
    v22[4] = CFSTR("proxyReqs");
    v22[5] = CFSTR("directInBytes");
    v21[6] = CFSTR("proxy_in_bytes");
    v21[7] = CFSTR("direct_out_bytes");
    v22[6] = CFSTR("proxyInBytes");
    v22[7] = CFSTR("directOutBytes");
    v21[8] = CFSTR("proxy_out_bytes");
    v21[9] = CFSTR("start_time");
    v22[8] = CFSTR("proxyOutBytes");
    v22[9] = CFSTR("startTime");
    v21[10] = CFSTR("end_time");
    v22[10] = CFSTR("endTime");
    v9 = objc_retainAutoreleasedReturnValue(
           +[NSDictionary dictionaryWithObjects:forKeys:count:](
             &OBJC_CLASS___NSDictionary,
             "dictionaryWithObjects:forKeys:count:",
             v22,
             v21,
             11));
    if ( (unsigned int)objc_msgSend(v7, "next") )
    {
      do
      {
        v10 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
        v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
        objc_msgSend(v10, "setObject:forKeyedSubscript:", v11, CFSTR("wifiOutBytes"));
        objc_release(v11);
        v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
        objc_msgSend(v10, "setObject:forKeyedSubscript:", v12, CFSTR("cellularOutBytes"));
        objc_release(v12);
        v17[0] = _NSConcreteStackBlock;
        v17[1] = 3254779904LL;
        v17[2] = sub_1000235B4;
        v17[3] = &unk_100718EE0;
        v13 = objc_retain(v7);
        v18 = v13;
        v19 = v10;
        v14 = objc_retain(v10);
        -[NSDictionary enumerateKeysAndObjectsUsingBlock:](v9, "enumerateKeysAndObjectsUsingBlock:", v17);
        -[NSMutableArray addObject:](v8, "addObject:", v14);
        objc_release(v19);
        objc_release(v18);
        objc_release(v14);
      }
      while ( ((unsigned int)objc_msgSend(v13, "next") & 1) != 0 );
    }
    objc_msgSend(v7, "close");
    -[FMDatabase close](v5, "close");
    objc_release(v5);
    v15 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithArray:](&OBJC_CLASS___NSArray, "arrayWithArray:", v8));
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
  }
  else
  {
    v15 = (NSArray *)objc_retain(__NSArray0__);
    objc_release(v5);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v15);
}
