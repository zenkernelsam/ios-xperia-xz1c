// +[DLWAmneziaWGJunkManager parsePacketGeneratorWithName:input:error:] @ 0x100154440
id __cdecl +[DLWAmneziaWGJunkManager parsePacketGeneratorWithName:input:error:](id a1, SEL a2, id a3, id a4, id *a5)
{
  id v8; // x20
  id v9; // x22
  void *v10; // x21
  int v11; // w3
  int v12; // w4
  int v13; // w5
  int v14; // w6
  int v15; // w7
  DLWAmneziaWGJunkGenerator *v16; // x19
  NSNumber *v17; // x19
  NSNumber *v18; // x24
  NSDictionary *v19; // x26
  void *v20; // x23
  DLWAmneziaWGJunkGenerator *v21; // x20
  __int64 v22; // x27
  void *v23; // x26
  int v24; // w3
  int v25; // w4
  int v26; // w5
  int v27; // w6
  int v28; // w7
  void *v29; // x19
  void *v30; // x28
  int v31; // w3
  int v32; // w4
  int v33; // w5
  int v34; // w6
  int v35; // w7
  void *v36; // x0
  int v37; // w3
  int v38; // w4
  int v39; // w5
  int v40; // w6
  int v41; // w7
  void *v42; // x28
  void *v43; // x19
  void *v44; // x24
  void *v45; // x22
  DLWAmneziaWGJunkGenerator *v46; // x21
  void *v47; // x22
  void *v48; // x24
  unsigned int v49; // w20
  NSNumber *v50; // x20
  void *v51; // x22
  void *v52; // x24
  DLWAmneziaWGJunkGenerator *v53; // x23
  DLWAmneziaWGJunkGenerator *v54; // x0
  void *v55; // x20
  int v56; // w3
  int v57; // w4
  int v58; // w5
  int v59; // w6
  int v60; // w7
  char v62; // [xsp+0h] [xbp-A0h]
  char v63[8]; // [xsp+8h] [xbp-98h]
  id v64; // [xsp+10h] [xbp-90h]
  void *v65; // [xsp+18h] [xbp-88h]
  id *v66; // [xsp+20h] [xbp-80h]
  _QWORD v67[2]; // [xsp+28h] [xbp-78h] BYREF
  _QWORD v68[2]; // [xsp+38h] [xbp-68h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "componentsSeparatedByString:", CFSTR("<")));
  if ( (unsigned __int64)objc_msgSend(v10, "count") <= 1 )
  {
    sub_100153C48((int)a5, 10, CFSTR("empty input: %@"), v11, v12, v13, v14, v15, (char)v9);
    v16 = 0;
    goto LABEL_23;
  }
  v66 = a5;
  v67[0] = CFSTR("c");
  v17 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
  v67[1] = CFSTR("t");
  v68[0] = v17;
  v18 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
  v68[1] = v18;
  v19 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v68,
            v67,
            2));
  v20 = -[NSDictionary mutableCopy](v19, "mutableCopy");
  objc_release(v19);
  objc_release(v18);
  objc_release(v17);
  *(_QWORD *)v63 = v9;
  v64 = v8;
  v21 = -[DLWAmneziaWGJunkGenerator initWithName:tagValue:](
          objc_alloc(&OBJC_CLASS___DLWAmneziaWGJunkGenerator),
          "initWithName:tagValue:",
          v8,
          v9);
  if ( (unsigned __int64)objc_msgSend(v10, "count") < 2 )
  {
LABEL_13:
    v16 = objc_retain(v21);
    goto LABEL_21;
  }
  v22 = 1;
  v65 = v10;
  while ( 1 )
  {
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectAtIndexedSubscript:", v22));
    if ( !objc_msgSend(v23, "length") )
    {
      v52 = v20;
      v53 = v21;
      sub_100153C48((int)v66, 11, CFSTR("empty tag in input: %@"), v24, v25, v26, v27, v28, (char)v10);
      v9 = *(id *)v63;
      v8 = v64;
LABEL_16:
      objc_release(v23);
      v16 = 0;
      v54 = v53;
      v20 = v52;
      goto LABEL_22;
    }
    v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v23, "componentsSeparatedByString:", CFSTR(">")));
    v30 = objc_msgSend(v29, "count");
    objc_release(v29);
    if ( v30 != (void *)2 )
    {
      v52 = v20;
      v53 = v21;
      v9 = *(id *)v63;
      sub_100153C48((int)v66, 12, CFSTR("ill formatted input: %@"), v31, v32, v33, v34, v35, v63[0]);
      v8 = v64;
      goto LABEL_16;
    }
    v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "parseTag:", v23));
    if ( !v36 )
    {
      sub_100153C48((int)v66, 13, CFSTR("Failed to parse tag"), v37, v38, v39, v40, v41, v62);
      goto LABEL_20;
    }
    v42 = v36;
    v43 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "generatorForTag:error:", v36, v66));
    if ( !v43 )
      goto LABEL_19;
    v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "name"));
    v45 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "objectForKeyedSubscript:", v44));
    objc_release(v45);
    objc_release(v44);
    if ( v45 )
      break;
LABEL_12:
    -[DLWAmneziaWGJunkGenerator appendGenerator:](v21, "appendGenerator:", v43);
    objc_release(v43);
    objc_release(v42);
    objc_release(v23);
    if ( ++v22 >= (unsigned __int64)objc_msgSend(v10, "count") )
      goto LABEL_13;
  }
  v46 = v21;
  v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "name"));
  v48 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "objectForKeyedSubscript:", v47));
  v49 = (unsigned int)objc_msgSend(v48, "boolValue");
  objc_release(v48);
  objc_release(v47);
  if ( !v49 )
  {
    v50 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v51 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "name"));
    objc_msgSend(v20, "setObject:forKeyedSubscript:", v50, v51);
    objc_release(v51);
    objc_release(v50);
    v21 = v46;
    v10 = v65;
    goto LABEL_12;
  }
  v55 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "name"));
  sub_100153C48((int)v66, 14, CFSTR("tag %@ needs to be unique"), v56, v57, v58, v59, v60, (char)v55);
  objc_release(v55);
  v21 = v46;
  v10 = v65;
LABEL_19:
  objc_release(v43);
  objc_release(v42);
LABEL_20:
  objc_release(v23);
  v16 = 0;
LABEL_21:
  v54 = v21;
  v9 = *(id *)v63;
  v8 = v64;
LABEL_22:
  objc_release(v54);
  objc_release(v20);
LABEL_23:
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v16);
}
