<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" tiledversion="1.12.2" name="custom" tilewidth="16" tileheight="16" tilecount="256" columns="16">
 <image source="../assets/custom.png" width="256" height="256"/>
 <tile id="0">
  <properties>
   <property name="collectible" value="doublejump"/>
  </properties>
  <animation>
   <frame tileid="0" duration="200"/>
   <frame tileid="1" duration="200"/>
   <frame tileid="2" duration="200"/>
   <frame tileid="3" duration="200"/>
  </animation>
 </tile>
 <tile id="16">
  <properties>
   <property name="deadly" type="bool" value="true"/>
  </properties>
 </tile>
 <tile id="17">
  <properties>
   <property name="deadly" type="bool" value="true"/>
  </properties>
 </tile>
 <tile id="18">
  <properties>
   <property name="deadly" type="bool" value="true"/>
  </properties>
 </tile>
 <tile id="19">
  <properties>
   <property name="deadly" type="bool" value="true"/>
  </properties>
 </tile>
 <tile id="32">
  <properties>
   <property name="collision" value="slabbottom"/>
   <property name="deadly" type="bool" value="true"/>
  </properties>
 </tile>
 <tile id="33">
  <properties>
   <property name="collision" value="slabright"/>
   <property name="deadly" type="bool" value="true"/>
  </properties>
 </tile>
 <tile id="34">
  <properties>
   <property name="collision" value="slabtop"/>
   <property name="deadly" type="bool" value="true"/>
  </properties>
 </tile>
 <tile id="35">
  <properties>
   <property name="collision" value="slableft"/>
   <property name="deadly" type="bool" value="true"/>
  </properties>
 </tile>
 <tile id="84">
  <properties>
   <property name="collectible" value="coin"/>
  </properties>
  <animation>
   <frame tileid="80" duration="150"/>
   <frame tileid="81" duration="150"/>
   <frame tileid="82" duration="150"/>
   <frame tileid="83" duration="150"/>
   <frame tileid="84" duration="150"/>
  </animation>
 </tile>
 <tile id="100">
  <properties>
   <property name="collision" value="jump"/>
  </properties>
  <animation>
   <frame tileid="96" duration="150"/>
   <frame tileid="97" duration="150"/>
   <frame tileid="98" duration="150"/>
   <frame tileid="99" duration="150"/>
   <frame tileid="100" duration="150"/>
  </animation>
 </tile>
 <tile id="112">
  <properties>
   <property name="collision" value="checkpoint"/>
  </properties>
 </tile>
 <tile id="113">
  <properties>
   <property name="collision" value="checkpoint"/>
  </properties>
 </tile>
 <tile id="114">
  <properties>
   <property name="collision" value="win"/>
  </properties>
 </tile>
 <tile id="115">
  <properties>
   <property name="collision" value="win"/>
  </properties>
 </tile>
 <tile id="128">
  <properties>
   <property name="collision" value="checkpoint"/>
  </properties>
 </tile>
 <tile id="129">
  <properties>
   <property name="collision" value="checkpoint"/>
  </properties>
 </tile>
 <tile id="130">
  <properties>
   <property name="collision" value="win"/>
  </properties>
 </tile>
 <tile id="131">
  <properties>
   <property name="collision" value="win"/>
  </properties>
 </tile>
</tileset>
