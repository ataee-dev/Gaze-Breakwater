-- CALDERA | Copper Quay
-- Player: WASD, Shift, mouse, LMB, R. 1 quay, 2 last blast, 3 crane.
-- All measurements in metres. The local +Z axis points out of a storefront.
local hud=15
local scenery,foundation,wall,pane,prop,car,palm,light,tank,road,gun,bird,ship,flag,stack =
    0,1,2,3,4,5,6,7,8,9,10,11,12,13,14
local box,metal,glass,tube,drum,orb,leaf,triangle,lamp,red,led,shard,paint,hot =
    0,1,2,3,4,5,6,7,8,9,10,11,12,13
local ivory,sand,cream,ink,iron,brass,copper,sea,blue,coal,redpaint =
    0xffedce,0xc9ac8b,0xf5cc89,0x172b33,0x35424a,0xe59940,0xc36a36,0x087a77,0x25516a,0x151923,0xd5352a
local walls={0xe28263,0x4ab4a5,0xf2bc66,0xe59979,0x81b3c9,0xc9583c,0x68ad99,0xe5ae83}
local shades={0xab2423,0x125461,0x20442f,0x202c49,0x9b4924,0x008580}
local signs={{"L","U","N","A"},{"C","O","P","A"},{"M","A","R","E"},{"S","O","L"},
    {"V","I","N","O"},{"C","A","F","E"},{"L","I","D","O"},{"G","E","L","A","T","O"}}
local glyph={A=0x25755,B=0x65656,C=0x34443,D=0x65556,E=0x74647,F=0x74644,G=0x34553,H=0x55755,
 I=0x72227,J=0x11152,K=0x55655,L=0x44447,M=0x57755,N=0x57775,O=0x25552,P=0x65644,Q=0x25573,
 R=0x65655,S=0x34216,T=0x72222,U=0x55557,V=0x55552,W=0x55775,X=0x55255,Y=0x55222,Z=0x71247,
 [0]=0x75557,[1]=0x26227,[2]=0x71247,[3]=0x71217,[4]=0x55711,[5]=0x74617,[6]=0x64757,[7]=0x71111,[8]=0x75757,[9]=0x75711}
local rand,sin,cos,rad=math.random,math.sin,math.cos,math.rad
local function choose(t) return t[rand(#t)] end
local function m(k,x,y,z,w,h,d,c,rx,ry,rz,lod,loose)
    instance(k,x,y,z,w,h,d,c,rx or 0,ry or 0,rz or 0,lod or 250,loose)
end
local function b(x,y,z,w,h,d,c,lod) m(box,x,y,z,w,h,d,c,0,0,0,lod) end
local function text(words,x,y,z,s,c,kind,range,side)
    for i=1,#words do
        local n=words[i]==0 and 0 or glyph[words[i]]
        for row=0,4 do
            local bits=(n>>(row*4))&7
            local u=0
            while u<3 do
                local start=u
                while u<3 and bits&(4>>u)~=0 do u=u+1 end
                if u>start then
                    local dx=s*((i-(#words+1)/2)*4+(start+u-3)/2)
                    local w=(u-start+.03)*s
                    if side then
                        m(kind or box,x,y+s*(row-2),z-dx*side,.025,s*1.03,w,c,0,0,0,range or 46)
                    else
                        m(kind or box,x+dx,y+s*(row-2),z,w,s*1.03,.024,c,0,0,0,range or 46)
                    end
                end
                u=u+1
            end
        end
    end
end
local function node(t,x,y,z,yaw,w,h,d,c,mass,speed)
    return assembly(t,x,y,z,yaw,w,h,d,c,mass or 60,speed or 0)
end
local function localSpace(x,z,yaw)
    local co,si=cos(rad(yaw)),sin(rad(yaw))
    return function(t,a,y,q,w,h,d,c,mass)
        return node(t,x+a*co+q*si,y,z-a*si+q*co,yaw,w,h,d,c,mass)
    end
end
local function flowers(x,y,z)
    b(x,y,z,1.26,.22,.33,0xb04725,36)
    for j=-2,2 do
        m(orb,x+j*.25,y+.16+rand()*.1,z,.35,.32,.35,0x568522,0,0,0,33)
        m(orb,x+j*.25,y+.23,z+.13,.17,.17,.17,j%2==0 and 0xf84651 or 0xffb528,0,0,0,30)
    end
end
local function balcony(i)
    b(0,-1.23,.57,2.93,.16,1.14,ivory)
    for _,y in ipairs({-1.11,-.37}) do
        b(0,y,1.08,2.9,.064,.06,ink,56)
        for side=-1,1,2 do b(side*1.42,y,.62,.06,.065,.93,ink,48) end
    end
    for j=-5,5 do b(j*.28,-.75,1.08,.04,.74,.042,ink,46) end
    if i%2==0 then flowers(.47,-.49,1.18)
    else b(-.53,-.78,1.136,.74,.91,.025,i%3==0 and sea or redpaint,42)
        b(-.53,-1.12,1.155,.74,.045,.02,ivory,40) end
end
local function house(x,z,yaw,idx,levels)
    local put=localSpace(x,z,yaw)
    local col,accent=walls[idx%#walls+1],shades[idx%#shades+1]
    local trim=idx%3==0 and cream or ivory
    local piers,backs,sides={},{},{}
    for j=0,3 do
        piers[j+1]=put(wall,(j-1.5)*3.4,1.95,0,.4,3.8,.52,sand,510)
        b(0,0,0,.4,3.8,.52,trim)
        for _,h in ipairs({-1.59,1.6}) do b(0,h,0,.48,.54,.64,sand,66) end
    end
    for j=1,3 do
        local u=(j-2)*3.4
        backs[j]=put(wall,u,1.95,-7.7,3.4,3.8,.36,col,1100)
        b(0,0,0,3.4,3.8,.36,col)
        put(pane,u,1.56,-.075,2.96,2.8,.1,blue,42)
        supported_by(piers[j],piers[j+1])
        m(glass,0,0,0,2.96,2.8,.09,idx%2==0 and 0x346380 or 0x214657)
        for v=-1,1 do b(v*1.37,0,.08,.063,2.79,.075,ink,61) end
        b(0,.64,.082,2.95,.067,.08,brass,63)
        b(0,-1.22,.082,2.95,.32,.08,accent)
        if j==2 then
            b(.34,-.32,.14,.08,.68,.06,brass,35)
            b(-.67,.24,.14,.9,.42,.04,ivory,38)
            text({"O","P","E","N"},-.67,.24,.176,.045,redpaint,box,34)
        else
            for v=-1,1 do
                m(lamp,v*.91,.98,.061,.46,.075,.05,ivory,0,0,0,40)
                b(v*.9,-.94,.087,.58,rand()*.4+.24,.06,choose({copper,cream,sea}),30)
            end
        end
        put(wall,u,3.43,0,3.4,.86,.54,accent,220)
        supported_by(piers[j],piers[j+1])
        b(0,0,0,3.4,.86,.54,accent)
        b(0,.395,.3,3.4,.075,.1,brass)
        b(0,-.394,.3,3.4,.068,.1,trim)
        if j==2 then text(signs[idx%#signs+1],0,0,.31,.105,ivory)
        else
            for k=-1,1 do m(metal,k*.29,0,.315,.13,.13,.06,brass,0,0,45,46) end
        end
        for k=-3,3 do
            local c=(k+j)%2==0 and trim or accent
            m(box,k*3.4/7,-.53,.81,.489,.073,1.32,c,13,0,0,82)
            b(k*3.4/7,-.788,1.439,.49,.25,.082,c,78)
        end
    end
    for j=1,2 do
        sides[j]=put(wall,(j-1.5)*9.82,1.95,-3.9,.32,3.8,7.23,col,1500)
        b(0,0,0,.32,3.8,7.23,col)
        b(0,-1.53,0,.36,.72,7.23,sand)
        for t=-1,1 do
            m(glass,(j-1.5)*.37,0,t*1.72,.079,2.4,2.92,blue)
            b((j-1.5)*.52,.62,t*1.72,.10,.08,2.92,trim)
            b((j-1.5)*.52,0,t*1.72,.10,2.4,.08,trim)
        end
        b((j-1.5)*.6,1.56,0,.25,.68,7.23,accent)
    end
    local roof={}
    for level=1,levels+1 do
        local y=3.98+(level-1)*3.33
        for j=1,3 do
            local u=(j-2)*3.4
            local floor=put(wall,u,y,-3.72,3.4,.24,8.15,trim,850)
            roof[j]=floor
            if level==1 then supported_by(piers[j],piers[j+1])
            else supported_by(piers[j]) end
            b(0,0,0,3.4,.24,8.15,trim)
            b(0,.114,4.089,3.4,.09,.19,sand,75)
            if level<=levels then
                piers[j]=put(wall,u,y+1.665,0,3.4,3.09,.36,col,890)
                supported_by(floor)
                b(0,0,0,3.4,3.09,.36,col)
                b(0,.94,.25,2.22,.18,.28,trim)
                b(0,-1.05,.25,2.24,.15,.32,trim)
                for side=-1,1,2 do
                    b(side*.97,-.064,.215,.106,1.93,.132,trim,72)
                    if idx%3~=2 then
                        b(side*1.26,-.048,.241,.414,1.936,.092,accent,63)
                        for k=-2,2 do b(side*1.26,k*.35,.299,.4,.043,.037,ink,30) end
                    end
                end
                if (level+idx)%2==0 or j==2 then balcony(j+level+idx) elseif level==1 then flowers(0,-.99,.48) end
                put(pane,u,y+1.61,.227,1.85,1.86,.064,blue,28)
                supported_by(piers[j])
                m(glass,0,0,0,1.85,1.86,.06,choose({0x285069,0x3e7290,0x20506b,0x4a7483}))
                b(0,0,.05,.077,1.86,.073,trim,66)
                b(0,.29,.05,1.85,.075,.073,trim,66)
                local prior=backs[j]
                backs[j]=put(wall,u,y+1.665,-7.7,3.4,3.09,.36,col,890)
                supported_by(prior,floor)
                b(0,0,0,3.4,3.09,.36,col)
                m(glass,0,0,-.2,1.65,1.65,.08,blue)
            else
                b(0,.28,3.84,3.4,.44,.42,col)
                b(0,.54,3.84,3.4,.1,.56,trim)
                if j==1 then
                    put(prop,u,y+.69,-3.48,2,1.12,1.51,iron,94)
                    supported_by(floor)
                    b(0,0,0,2,1.12,1.5,0x89857a)
                    for k=-2,2 do b(0,k*.16,.77,1.65,.072,.062,ink,50) end
                end
            end
        end
        if level<=levels then
            for j=1,2 do
                local old=sides[j]
                sides[j]=put(wall,(j-1.5)*9.82,y+1.665,-3.91,.32,3.09,7.26,col,950)
                supported_by(old)
                b(0,0,0,.32,3.09,7.26,col)
                for u=-1,1 do
                    m(glass,(j-1.5)*.37,0,u*2.35,.08,1.81,1.46,blue)
                    b((j-1.5)*.49,-1,u*2.35,.29,.148,1.68,trim)
                end
            end
        end
    end
    return roof
end

local function boulevard()
    node(foundation,0,-.851,0,0,138,1,138,0x493a31)
    b(0,0,0,138,1,138,0x493a31)
    for yaw=0,90,90 do
        for i=-10,10 do
            local q=i*5
            if yaw==0 or math.abs(i)>1 then
                local put=localSpace(0,0,yaw)
                for side=-1,1,2 do
                    put(road,side*3.47,-.17,q,6.94,.34,5,0x41404a,340)
                    b(0,0,0,6.94,.34,5,0x41414b)
                    if math.abs(i)>1 then
                        b(-3.34*side,.177,0,.108,.013,5,0xffb025)
                        b(.12*side,.178,0,.119,.014,2.4,ivory)
                        b(2.94*side,.177,0,.066,.013,4.14,0xc0ad8e)
                        if i%4==0 then
                            m(drum,-side,.186,-.88,.75,.019,.75,ink,0,0,0,39)
                            for line=-2,2 do b(-side+line*.11,.199,-.88,.046,.014,.45,iron,32) end
                        end
                        put(road,side*8.6,-.085,q,3.32,.51,5,0xd4bea1,325)
                        b(0,0,0,3.32,.51,5,0xd4bea1)
                        for j=-2,2 do
                            b(-1.54*side,.16,j,.23,.26,.989,j%2==0 and ivory or redpaint)
                            b(0,.26,j,3.05,.011,.022,0x95816e,46)
                        end
                        if math.abs(i)==2 then
                            for j=0,5 do b((j-2.5)*.995,.181,-1.34* (i>0 and 1 or -1),.6,.02,1.96,ivory) end
                        end
                    end
                end
            end
        end
    end
end

local function taxi(x,z,yaw,col,speed,van)
    node(car,x,.793,z,yaw,2.04,1.54,4.19,col,1060,speed)
    m(paint,0,-.29,0,2.01,.71,4.2,col)
    m(paint,0,.06,0,2.05,.15,4.14,col)
    m(metal,0,-.54,0,2.06,.16,4.27,iron)
    m(paint,0,.46,van and -.4 or -.17,1.83,.704,van and 3.34 or 2.61,col)
    m(metal,0,.83,van and -.4 or -.175,1.93,.106,van and 3.34 or 2.69,col,0,0,0,100,true)
    for j=-1,1,2 do
        m(glass,0,.462,j==1 and 1.262 or (van and -2.078 or -1.6),1.69,.55,.061,0x264865,j* -14,0,0,90,true)
        for k=-1,1,2 do
            m(glass,j*.93,.463,k*.58-.12,.04,.529,1.02,0x33536a,0,0,0,96,true)
            b(j*1.028,-.078,k*.66,.049,.048,.29,ivory,30)
            m(tube,j*.972,-.421,k*1.389,.734,.285,.734,coal,0,0,90)
            m(tube,j*1.125,-.421,k*1.389,.45,.041,.45,sand,0,0,90,52)
            m(tube,j*1.15,-.421,k*1.389,.24,.048,.24,iron,0,0,90,43)
        end
        m(metal,j*1.08,.242,.904,.24,.144,.186,ink,0,0,0,43,true)
        b(j*1.01,-.291,0,.046,.098,4,ink)
        m(lamp,j*.73,-.125,2.105,.413,.215,.041,ivory)
        m(red,j*.7,-.125,-2.105,.52,.217,.041,redpaint)
        b(0,-.454,j*2.15,.571,.144,.034,cream,56)
        m(metal,0,-.35,j*2.135,2.09,.127,.133,0x929482,0,0,0,100,true)
    end
    b(0,-.14,2.118,1.03,.32,.052,ink)
    for j=-1,1 do b(0,-.149+j*.086,2.157,1.03,.021,.029,0xaaa79b,36) end
    text({2,1,9},0,-.454,2.18,.022,ink,box,24)
    if speed~=0 then m(lamp,0,.974,0,.64,.2,.26,cream) end
end
local function tree(x,z,h)
    node(palm,x,h*.5+.17,z,0,.48,h,.48,0x814024,190)
    m(drum,0,0,0,.454,h,.45,0x885031)
    for i=0,10 do m(drum,0,h*(i/11-.47),0,.511,.13,.51,0x583727,0,0,0,55) end
    for i=1,14 do
        m(leaf,0,h*.5,0,.85,1.95,rand(24,36)/10,choose({0x53791f,0x708923,0x32692a,0x1d582e}),i%2*22-10,i*137,0,128)
    end
    for i=1,6 do m(orb,sin(i)*.27,h*.5-.24,cos(i)*.3,.44,.53,.44,0x94742a,0,0,0,46,true) end
end
local function pole(x,z,yaw,signal)
    node(light,x,2.85,z,yaw,.24,5.4,.24,iron,83)
    m(tube,0,0,0,.162,5.44,.162,ink)
    m(tube,0,-2.24,0,.316,.937,.316,ink)
    for _,y in ipairs({-2.5,-1.8,2.33}) do m(tube,0,y,0,.31,.095,.31,brass) end
    m(metal,0,2.46,.294,.13,.119,.97,ink,-36,0,0)
    b(0,2.72,1.155,.145,.15,1.415,ink)
    m(paint,0,2.71,1.96,.79,.226,1.125,iron,0,0,0,97,true)
    m(lamp,0,2.578,1.96,.677,.055,.92,ivory,0,0,0,97,true)
    if signal then
        b(0,2.47,2.7,.095,.115,5.46,ink)
        b(0,1.8,5.311,.36,1.49,.62,ink)
        for i=-1,1 do
            m(i==1 and red or drum,.218,1.81+i*.44,5.31,.324,.09,.324,i==1 and redpaint or iron,0,0,90,88,true)
            m(i==-1 and led or drum,-.218,1.81+i*.44,5.31,.324,.09,.324,i==-1 and sea or iron,0,0,90,88,true)
        end
        b(0,.97,.99,.14,.53,2.79,sea)
        for side=-1,1,2 do
            text({"Q","U","A","Y","A","V"},side*.093,.97,.99,.067,ivory,box,43,side)
        end
        for _,s in ipairs({-1,1}) do b(0,.97+s*.221,.99,.16,.031,2.81,ivory) end
    end
end
local function pot(x,z)
    node(prop,x,.626,z,0,.82,.92,.82,copper,29)
    m(drum,0,-.09,0,.714,.74,.714,0xaf5533)
    m(drum,0,.217,0,.827,.165,.827,copper)
    for i=1,9 do
        m(orb,sin(i)*.26,.39+rand()*.31,cos(i)*.27,.52,.54,.52,choose({0x619634,0x347834,0x7d9628}))
        m(orb,sin(i)*.432,.61+rand()*.14,cos(i)*.432,.195,.19,.19,0xf0384a,0,0,0,30)
    end
end
local function street(x,z,yaw)
    local put=localSpace(x,z,yaw)
    put(prop,0,.77,0,2.2,1.16,.71,0xab653a,52)
    for i=-2,2 do
        b(0,-.091,i*.135,2.23,.092,.116,0xb2622b)
        b(0,.274+i*.112,-.311,2.23,.09,.083,0xc27737)
    end
    for s=-1,1,2 do b(s*.83,-.319,0,.102,.58,.64,ink) end
    put(prop,2.02,.739,0,.783,1.12,.78,sea,35)
    m(drum,0,0,0,.78,1.12,.78,sea)
    for s=-1,1 do m(tube,0,s*.479,0,.826,.092,.826,iron) end
    b(0,.237,.37,.45,.189,.04,coal)
    put(prop,-1.9,.61,1.59,.523,.89,.52,redpaint,37)
    m(tube,0,0,0,.36,.91,.36,redpaint)
    m(orb,0,.405,0,.457,.275,.457,redpaint)
    m(tube,0,.123,0,.227,.665,.227,brass,0,0,90)
end

local function still(x,y,z,h)
    node(tank,x,y+h*.5,z,0,2.77,h,2.77,copper,810)
    m(tube,0,-.074*h,0,2.66,h*.72,2.66,copper)
    for _,q in ipairs({-.414,-.32,.11,.24}) do m(tube,0,q*h,0,2.755,.136,2.755,brass) end
    m(orb,0,.26*h,0,2.72,h*.33,2.72,copper)
    m(tube,0,.43*h,0,.6,.16*h,.6,brass)
    m(tube,1.08,.51*h,0,.31,2.4,.31,copper,0,0,90,120,true)
    m(tube,-.96,-.09*h,1.03,.12,h*.58,.12,brass)
    m(tube,0,0,1.38,.67,.23,.67,ink,90)
    m(drum,0,0,1.51,.56,.05,.56,ivory,90)
    m(box,.049,.072,1.56,.04,.24,.046,redpaint,0,0,-38)
end
local function foundry()
    local roof=house(0,-50,0,6,2)
    for s=-1,1,2 do
        still(s*6.86,.02,-50,9.3)
        still(s*9.98,.02,-51,7.1)
        local prev
        for i=1,5 do
            local id=node(stack,s*4.34,2.44+(i-1)*4.88,-61,0,2.26,4.88,2.26,0x96422a,912)
            if prev then supported_by(prev) end
            prev=id
            m(drum,0,0,0,2.27,4.88,2.27,i%2==0 and ivory or 0xab4029)
            m(tube,0,2.34,0,2.5,.19,2.5,ink)
        end
    end
    node(wall,0,12.784,-51,0,6.8,4,3.8,0xc45c38,1300)
    supported_by(roof[1],roof[2],roof[3])
    b(0,0,0,6.8,4,3.8,0xca6148)
    b(0,2,0,7.2,.39,4.13,ivory)
    m(tube,0,0,1.97,3.61,.3,3.61,brass,90)
    m(drum,0,0,2.14,3.2,.12,3.2,ink,90)
    for i=1,12 do m(lamp,sin(rad(30*i))*1.36,cos(rad(30*i))*1.36,2.23,.078,.247,.07,cream,0,0,-30*i) end
    m(lamp,.38,.38,2.29,.12,1.15,.06,cream,0,0,-45)
    m(lamp,-.23,.144,2.29,.115,.71,.06,cream,0,0,58)
end
local function launcher()
    node(gun,0,0,0,0,1,1,1,iron)
    local black,amber=0x1b2029,0xff950b
    local function barrel(z,r,l,c,k) m(k or tube,0,0,z,r,l,r,c,90) end
    barrel(-.84,.313,.76,black)
    barrel(-.65,.366,.552,amber,drum)
    barrel(-1.122,.409,.229,amber,drum)
    for i=0,4 do barrel(-.973-.056*i,.415+i*.006,.019,black) end
    barrel(-.92,.341,.015,0xbcc4bd,led)
    barrel(-.432,.358,.072,black)
    for i=0,3 do
        m(metal,-.135,.098,-.531-i*.057,.062,.025,.024,ink,0,0,-43)
        b(0,.222,-.48-i*.051,.183,.034,.023,black)
    end
    m(paint,0,.183,-.592,.209,.081,.485,black)
    b(0,.222,-.423,.187,.032,.205,iron)
    m(metal,0,.247,-.418,.171,.035,.194,coal,19)
    for i=-2,2 do m(led,i*.029,.266,-.429,.016,.009,.092,0x215457,19,0,0,45,true) end
    for s=-1,1,2 do
        b(s*.112,.172,-.837,.028,.102,.069,iron)
        b(s*.112,.228,-.837,.025,.021,.063,brass)
        b(s*.17,-.022,-.731,.044,.058,.308,black)
        for j=0,2 do m(tube,s*.193,-.015,-.62-j*.098,.029,.018,.029,sand,0,0,90) end
    end
    for j=-1,1 do
        m(metal,j*.11,.214,-.714,.022,.042,.192,iron)
        m(paint,j*.182,-.034,-.592,.038,.123,.123,black)
    end
    b(0,.215,-1.156,.027,.069,.056,ink)
    m(hot,0,.254,-1.156,.018,.015,.022,amber)
    m(paint,-.144,-.172,-.782,.123,.193,.231,iron,-23,0,30)
    for j=0,3 do m(tube,-.173,-.101,-.72-j*.054,.063,.133,.067,black,0,0,-22) end
    m(tube,-.159,-.283,-.659,.171,.426,.171,ink,128,0,12)
end

-- The steam ships and volcanic islands sit beyond the playable quay.
local function coast()
    node(scenery,0,-1.69,0,0,1,1,1,sea)
    b(0,0,0,650,.16,650,0x12778b)
    for i=1,380 do
        local x,z=rand(-128,128),rand(-128,128)
        if math.max(math.abs(x),math.abs(z))>69 then
            b(x,.11,z,rand(1,7),.033,.22,choose({0x3da6b6,0x68b5ad,0x228798}))
        end
    end
    for i=1,42 do
        local t=rad(i*137)
        local r=rand(145,204)
        local y=rand(8,38)
        m(orb,sin(t)*r,-6,cos(t)*r,rand(48,85),2*y,rand(45,76),choose({0x314f61,0x416679,0x345661}),0,0,0,340)
    end
    for i=1,10 do
        local x,z=cos(i*2.4)*107,sin(i*2.4)*107
        m(paint,x,.34,z,8,1.52,2.38,ivory)
        b(x,4.91,z,.13,9.42,.13,ink)
        m(triangle,x+1.82,5.23,z,3.54,8.48,.06,i%2==0 and redpaint or ivory,0,0,180)
    end
    for i=1,13 do
        node(bird,rand(-38,38),rand(10,18),rand(-38,19),83,1,1,1,ivory,1,rand(3,6))
        for s=-1,1,2 do
            m(box,s*.22,.081,0,.481,.042,.193,ivory,0,0,s*21)
            m(box,s*.535,.115,-.09,.284,.033,.125,ink,0,s*24,-s*16)
        end
    end
    node(ship,-3,23,-14,90,1,1,1,ivory,1,1.2)
    m(orb,0,0,0,5.38,5.51,15.2,0xffd185)
    for i=-1,1 do m(tube,0,0,i*2.35,i==0 and 5.57 or 5.31,.155,i==0 and 5.57 or 5.31,redpaint,90) end
    m(orb,0,-.52,0,4.62,4.71,14.61,0xe34924)
    m(paint,0,-2.61,.3,1.32,1.3,3.45,0xdc873b)
    for j=-2,2 do b(-.682,-2.81,.32+j*.532,.035,.43,.33,ink) end
    for s=-1,1,2 do
        m(box,0,1.55*s,-6.69,.195,2.97,1.711,redpaint,s*25)
        b(1.75*s,0,-6.52,2.82,.16,1.61,redpaint)
    end
end
local function garland(z,h)
    local anchors={}
    for s=-1,1,2 do
        local id=node(light,s*8.15,h*.5+.17,z,0,.13,h,.13,iron,37)
        m(tube,0,0,0,.108,h,.108,ink)
        m(lamp,0,h*.5,0,.265,.265,.265,cream)
        anchors[(s+3)/2]=id
    end
    for i=-12,12 do
        local y=h-1.6+i*i*.0115
        node(flag,i*.653,y,z,0,.58,.75,.062,brass,1)
        supported_by(anchors[1],anchors[2])
        m(box,0,0,0,.68,.032,.03,ink,0,0,i*1.95)
        m(triangle,0,-.41,0,.557,.806,.036,choose({cream,redpaint,sea,0xf48422,ivory}),0,rand(-13,13),i*1.78)
    end
end
local function yard(x,z)
    -- Low masonry warehouses with sawtooth vents and rooftop boilers.
    local put=localSpace(x,z,0)
    local columns={}
    for j=-1,1 do
        for sign=-1,1,2 do
            local id=put(wall,4.21*j,3,sign*4.86,4.2,6,.35,0xbd6b44,1600)
            if sign==1 then columns[j]=id end
            b(0,0,0,4.2,6,.35,0xad6241)
            b(-1.94,0,0,.34,6,.54,sand)
            m(glass,0,1.28,sign*.204,3.08,2.14,.073,blue)
            for k=-2,2 do b(k*.61,1.28,sign*.251,.06,2.17,.078,iron,72) end
            b(0,1.28,sign*.251,3.08,.087,.07,iron)
            b(0,-1.37,sign*.197,3.12,3.19,.069,iron)
        end
        local id=put(wall,j*4.21,6.11,0,4.19,.25,10.36,ink,1050)
        supported_by(columns[j])
        b(0,0,0,4.19,.25,10.36,iron)
        m(metal,0,.63,0,3.94,.188,9.65,0x557672,0,0,-13)
        m(glass,-1.77,.57,0,.12,.89,9.48,blue)
        columns[j]=id
    end
    for s=-1,1,2 do
        put(wall,6.16*s,3,0,.31,6,9.29,0xad6241,1350)
        b(0,0,0,.32,6,9.29,0xad6241)
        for j=-1,1 do m(glass,.178*s,1.34,2.91*j,.051,1.6,2.48,blue) end
        still(x+3.88*s,7.37,z,4.19)
        supported_by(columns[s])
        for i=1,3 do
            put(prop,s*7.82,.59,(i-2)*1.13,.91,1.15,.91,copper,61)
            m(drum,0,0,0,.91,1.15,.91,copper)
            for j=-1,1 do m(tube,0,j*.461,0,.94,.062,.94,ink) end
        end
    end
end
local function details()
    for s=-1,1,2 do
        for t=-1,1,2 do
            for j=0,1 do
                yard(s*(27+j*19),t*30)
                for k=1,3 do tree(s*(22+j*19+k*3),t*39,rand(6,10)) end
                still(s*(22+j*16),0,t*44,6+j*3)
            end
        end
        for j=-3,3 do
            if math.abs(j)>1 then
                pole(j*12.69,s*7.6,s==1 and 180 or 0,false)
                tree(j*12.69+5,s*8.12,6.7)
                pot(j*12.69+2,s*8.73)
                taxi(j*12.69,-s*5.45,s*90,choose({sea,ivory,brass,redpaint}),0,false)
            end
        end
    end
    for _,z in ipairs({-17,5,35}) do garland(z,8.5) end
    coast()
end

function build_quay(seed)
    math.randomseed(seed)
    boulevard()
    for s=-1,1,2 do
        local yaw=-s*90
        for j=0,3 do
            for sign=-1,1,2 do
                local z=sign*(12.67+j*10.38)
                house(10.21*s,z,yaw,5+s+j+(sign+1)*2,2+(j+(s+1)/2)%3)
            end
        end
        for j=0,2 do
            for t=-1,1,2 do house(s*(23.4+j*10.38),t*10.28,t==1 and 180 or 0,7+s+j+t,2+j%2) end
        end
        for j=-3,3 do
            if j~=0 then
                tree(s*7.9,j*12.23+s*1.28,rand(62,85)/10)
                pole(s*7.26,j*13.7-4.4,yaw,j==1)
                pot(s*9.26,j*12.42+3.46)
                street(s*8.46,j*12.38-3.88,yaw)
            end
        end
        for i=1,5 do
            taxi(s*5.36,({23.6,11,-14,-27,38})[i]+s*1.51,s==1 and 180 or 0,
            i==1 and (s==1 and 0x324682 or redpaint) or choose({0xe14829,0xe3aa38,0x344c89,0xe3ded3,sea}),0,i%3==0)
        end
        taxi(s*2.39,-s*9.5,s==1 and 180 or 0,s==1 and redpaint or ivory,6.4,false)
        taxi(-s*31,s*2.7,s*90,brass,5.2,true)
        still(s*12.65,.18,50,5)
    end
    foundry()
    details()
    launcher()
    -- HUD coordinates in design pixels, pinned to the two upper corners.
    node(hud,-1,0,0,0,1,1,1,ivory)
    local title={"C","A","L","D","E","R","A"}
    local sub={"C","O","P","P","E","R",0,"Q","U","A","Y"}
    text(title,149,-50,-2,4.87,ink)
    text(title,148,-48,0,4.87,ivory)
    text(sub,148,-72,-2,2,ink)
    text(sub,147,-70,0,2,ivory)
    m(drum,52,-54,0,36,.4,36,0xffaf21,90)
    b(52,-57,1,38,4,.2,ink)
    b(52,-65,1,33,3,.2,ink)
    node(hud,1,0,0,0,1,1,1,ivory)
    local label={"D","E","S","T","R","U","C","T","I","O","N"}
    text(label,-119,-48,-2,2.52,ink)
    text(label,-120,-46,0,2.52,ivory)
    for i=0,15 do b(-197+i*10.4,-66,-.42,8.5,4,.2,ink) end
end
