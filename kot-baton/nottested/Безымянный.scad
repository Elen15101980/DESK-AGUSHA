// =========================================================================
// KOT-BATON V5.8 (TFT 1.8" 160x128 + ESP32-WROOM-32 + ДИНАМИК 20x30 + 2 ТАЧА)
// ЧАСТЬ 1 ИЗ 3: ПАРАМЕТРЫ, ГЕОМЕТРИЯ И УВЕЛИЧЕННЫЕ СЪЁМНЫЕ УШКИ
// =========================================================================

// 1. РЕЖИМ ПРОСМОТРА И ВЫБОР ДЕТАЛЕЙ ДЛЯ ПЕЧАТИ
assemble_view = false; // true = собранный вид, false = раскладка на стол (крышей вниз)
show_mockups  = false; // true = показать 3D-макеты электроники внутри
print_shell   = true;  // 1. Основной корпус (печатается крышей на стол, без поддержек!)
print_base    = true;  // 2. Нижняя крышка с монолитным ложем под плату 51x66 мм (колодец 4.2 мм под пайку)
print_ears    = true;  // 3. Увеличенные съёмные ушки 2 шт. (клеятся в пазы на крыше)
print_feet    = true;  // 4. Съёмные ножки 4 шт.
print_bezel   = true;  // 5. Прямоугольная рамка дисплея TFT 1.8"
print_tft_ret = true;  // 6. Тонкая глухая задвижка дисплея (вставляется СНИЗУ поверх штырей!)

// 2. ЕДИНАЯ ТОЛЩИНА ВСЕХ СТЕНОК И БЕЗОПАСНАЯ ГЛУБИНА ГРАВИРОВКИ
wall      = 2.6;  // Единая толщина ВСЕХ стенок корпуса (перед, зад, бока, крыша = 2.6 мм)
bt        = 2.8;  // Глубина посадки нижней крышки в корпус
fh        = 2.5;  // Высота ножек
cr        = 6.0;  // Радиус скругления углов корпуса

eng_w     = 1.45; // Ширина линий декоративной гравировки
eng_d     = 0.55; // Глубина гравировки на стенках 2.6 мм (остаётся 2.05 мм монолита)
top_eng_d = 0.35; // Мелкая глубина пазов на крыше (0.35 мм — без риска дыры при печати!)

// 3. ВНУТРЕННИЕ И НАРУЖНЫЕ ГАБАРИТЫ КОРПУСА
iw = 68.0; // Внутренняя ширина
ih = 60.0; // Внутренняя высота
id = 76.0; // Внутренняя глубина
ow_o = iw + wall*2;      // 73.2 мм
oh_o = ih + bt + wall;   // 65.4 мм
od_o = id + wall*2;      // 81.2 мм

// 4. ДВА МОНОЛИТНЫХ КАРМАНА ТАЧ-КНОПОК НА ПОТОЛКЕ + КОНТУРНЫЕ МЕТКИ НА МАКУШКЕ
touch_wall = 1.25; // Толщина глухой мембраны крыши над сенсорами (минус 0.35 паз = 0.90 мм монолита)
touch_slot = 4.8;  // Высота паза салазок под провода и штыри пайки (4.8 мм)
touch_z    = 36.0; // Позиция зоны касания по глубине крыши

// Карман №1 (слева): маленькая красная TTP223 (~11.5 x 15 мм)
t1_w = 12.4; t1_l = 16.0; t1_x = -15.5;
// Карман №2 (справа): крупная синяя TTP223 со штырями (~23 x 23 мм)
t2_w = 24.2; t2_l = 24.2; t2_x = 9.5;

// 5. ПЛАТА РАСШИРЕНИЯ ESP32-WROOM-32 (51 x 66 ММ) И РАЗЪЁМЫ СЗАДИ
exp_w = 51.8;
exp_l = 66.8;
exp_x = 0.0;
sh    = 3.6; // Высота полочек ложа (+ 0.6 мм углубление дна = 4.2 мм колодец под пайку!)

// Единая базовая плоскость всех 3 разъёмов по верхнему краю текстолита (Y = bt + sh + 1.6 = 8.0 мм)
pcb_top_y = bt + sh + 1.6;   // 8.0 мм
port_y0   = pcb_top_y - 0.2; // 7.8 мм (нижние грани всех 3 окон строго на одной плоскости!)

// Квадратно-скруглённый чёрный DC 5.5x2.1 (справа)
dc_x   = 18.6; dc_w = 9.0; dc_h = 11.2;
dc_y   = port_y0 + dc_h/2;   // 13.4 мм

// Micro-USB (утолщённая перемычка 2.7 мм до DC — без наползания окон и фасок)
usb2_x = 7.2;  usb2_w = 8.4; usb2_h = 4.4;
usb2_y = port_y0 + usb2_h/2; // 10.0 мм

// USB-C (11.5 мм левее Micro-USB)
usb1_x = -12.5; usb1_w = 10.0; usb1_h = 4.6;
usb1_y = port_y0 + usb1_h/2; // 10.1 мм

// 6. ДИСПЛЕЙ 1.8" TFT ST7735 160x128 (ЗАДВИЖКА ВСТАВЛЯЕТСЯ СНИЗУ ПОВЕРХ ШТЫРЕЙ!)
tft_w       = 56.6; // Ширина красной платы 1.8" с допуском
tft_h       = 35.2; // Высота красной платы 1.8" с допуском
tft_dx      = 50.5; // Межосевое расстояние отверстий по ширине
tft_dy      = 29.5; // Межосевое расстояние отверстий по высоте
tft_mat_w   = 35.6; // Видимое окно экрана (ширина)
tft_mat_h   = 28.6; // Видимое окно экрана (высота)
tft_glass_y = 36.0;
tft_pcb_y   = 36.0;

// 7. ДИНАМИК 8 ОМ 1 ВТ (20 x 30 ММ) И УСИЛИТЕЛЬ MAX98357A (ПОДНЯТЫ ВЫШЕ ПРОВОДОВ DUPONT!)
spk_w = 20.6; spk_l = 30.6; spk_t = 4.6;
spk_y = 39.5; spk_z = 28.0; // Нижний край на Y=29.2 мм — свободный доступ к левым пинам DuPont!

amp_w = 19.6; amp_l = 18.6;
amp_y = 39.5; amp_z = 56.5; // Сразу за динамиком, выше проводов DuPont!

// Монолитная полочка под возможный аккумулятор на правой стенке (также выше проводов DuPont!)
bat_shelf_y = 39.0;
bat_shelf_w = 9.5;
bat_shelf_l = 52.0;

// Координаты и габариты увеличенных съёмных ушек на крыше
ear_x     = 22.5;
ear_z     = 12.0;
ear_depth = 16.5;

base_w = iw + 1.1; base_d = id + 1.1;
foot_off = 9.5;
$fn = 48;

// 8. ВСПОМОГАТЕЛЬНЫЕ МОДУЛИ ГЕОМЕТРИИ И ГРАВИРОВКИ
module rbox(x,y,z,r){
 translate([0,0,z/2]) rotate([-90,0,0]) hull()
  for(a=[-x/2+r,x/2-r]) for(b=[-z/2+r,z/2-r]) translate([a,b,0]) cylinder(h=y,r=r);
}
module oval_frame(x,y,z,r){
 hull() for(a=[-x/2+r,x/2-r]) for(b=[-y/2+r,y/2-r]) translate([a,b,0]) cylinder(h=z,r=r,center=true);
}
module eng_contour(x,y,r,d=eng_d){
 difference(){
  oval_frame(x,y,d*2,r);
  oval_frame(x-eng_w*2,y-eng_w*2,d*2+0.6,max(0.4,r-eng_w));
 }
}
module eng_stroke(len,d=eng_d){ oval_frame(len,eng_w,d*2,eng_w/2); }

// 9. УВЕЛИЧЕННЫЕ СЪЁМНЫЕ УШКИ (ПЕЧАТАЮТСЯ ОТДЕЛЬНО И КЛЕЯТСЯ В ПАЗЫ НА КРЫШЕ)
module ear_single(sx){
 difference(){
  hull(){
   translate([-sx*6.4, 0,    0]) cylinder(h=ear_depth, r=1.8);
   translate([sx*6.4,  0,    0]) cylinder(h=ear_depth, r=1.8);
   translate([sx*1.0,  11.5, 0]) cylinder(h=10.5,      r=2.4);
  }
  difference(){
   hull(){
    translate([-sx*3.8, 2.2, 0]) cylinder(h=eng_d*2+0.4, r=1.1, center=true);
    translate([sx*3.8,  2.2, 0]) cylinder(h=eng_d*2+0.4, r=1.1, center=true);
    translate([sx*0.6,  8.5, 0]) cylinder(h=eng_d*2+0.4, r=1.3, center=true);
   }
   hull(){
    translate([-sx*(3.8-eng_w*1.05), 2.2+eng_w*0.85, 0]) cylinder(h=eng_d*2+0.8, r=0.4, center=true);
    translate([sx*(3.8-eng_w*1.05),  2.2+eng_w*0.85, 0]) cylinder(h=eng_d*2+0.8, r=0.4, center=true);
    translate([sx*0.6, 8.5-eng_w*1.25, 0]) cylinder(h=eng_d*2+0.8, r=0.4, center=true);
   }
  }
 }
}

module ears_pair(){
 translate([-14, 0, 0]) ear_single(-1);
 translate([14,  0, 0]) ear_single(1);
}
// =========================================================================
// ЧАСТЬ 2 ИЗ 3: ОСНОВНОЙ МОНОЛИТНЫЙ КОРПУС (SHELL)
// =========================================================================
// Сквозные салазки под тач-кнопки БЕЗ торцевых ограничителей (открыты спереди и сзади)
module touch_pocket(cx, cz, pw, pl, slot_h){
 tk_wall = 1.6;
 tk_h  = slot_h + tk_wall;
 tk_w  = pw + tk_wall*2;
 difference(){
  translate([cx, ih - tk_h/2, cz]) cube([tk_w, tk_h, pl], center=true);
  // Сквозной паз высотой slot_h (4.8 мм) от начала до конца
  translate([cx, ih - slot_h/2 + 0.2, cz]) cube([pw, slot_h + 0.4, pl + 1.0], center=true);
  // Открытый просвет снизу для выхода проводов и штырей пайки
  translate([cx, ih - tk_h/2 - 0.4, cz]) cube([pw - 3.6, tk_h + 1.2, pl + 1.0], center=true);
 }
}

module shell(){
 sy = ih + wall;
 oy = tft_glass_y;
 py = tft_pcb_y;

 tail_y = 35.0;
 tail_w = 13.0;
 tail_dy = tail_w/2 - eng_w/2;
 tail_x0 = -6.0;
 x_corn = ow_o/2 - 7.0;
 z_corn = od_o - 7.0;

 union(){
  difference(){
   // Оболочка с единой толщиной всех стенок wall = 2.6 мм
   rbox(ow_o, sy, od_o, 7.0);

   // Внутренняя полость
   r_in = max(2.0, cr - wall/2);
   translate([0, -1.0, wall]) rbox(iw, ih + 1.0, id, r_in);

   // Ступенька посадки нижней крышки снизу
   translate([0, -0.5, wall - 0.85]) rbox(iw + 1.7, bt + 0.5, id + 1.7, r_in + 0.85);

   // 1. Окно под дисплей 1.8" (35.6 x 28.6 мм) с фаской
   translate([0, oy, -0.5]) hull(){
    oval_frame(tft_mat_w, tft_mat_h, 0.2, 2.2);
    translate([0, 0, wall + 0.8]) oval_frame(tft_mat_w + 2.2, tft_mat_h + 2.2, 0.2, 2.8);
   }

   // 2. Акустическая перфорация под динамик 20x30 мм на левой стенке (поднята вместе с spk_y = 39.5)
   for(dy=[-7.0, -3.5, 0, 3.5, 7.0]) for(dz=[-10.5, -7.0, -3.5, 0, 3.5, 7.0, 10.5])
    if(abs(dy) < 5.5 || abs(dz) < 8.5)
     translate([-ow_o/2 + wall/2, spk_y + dy, spk_z + dz]) rotate([0,90,0]) cylinder(h=wall + 2.6, d=2.0, center=true);

   // 3. Разъёмы питания на задней стенке (нижние грани строго на одной плоскости port_y0, толстая перемычка 2.7 мм)
   translate([usb1_x, usb1_y, od_o - wall/2]) oval_frame(usb1_w, usb1_h, wall + 3.5, 1.8);
   translate([usb1_x, usb1_y, od_o - 0.40])   oval_frame(usb1_w + 0.8, usb1_h + 0.8, 1.0, 2.1);

   translate([usb2_x, usb2_y, od_o - wall/2]) oval_frame(usb2_w, usb2_h, wall + 3.5, 1.6);
   translate([usb2_x, usb2_y, od_o - 0.40])   oval_frame(usb2_w + 0.8, usb2_h + 0.8, 1.0, 1.9);

   translate([dc_x, dc_y, od_o - wall/2]) oval_frame(dc_w, dc_h, wall + 3.5, 1.2);
   translate([dc_x, dc_y, od_o - 0.40])   oval_frame(dc_w + 0.8, dc_h + 0.8, 1.0, 1.5);

   // 4. Вентиляционные прорези — полоски внутри хвоста
   for(vx=[-2.0, 3.6, 9.2, 14.8, 20.4, 26.0])
    translate([vx, tail_y, od_o - wall/2]) rotate([0, 0, -14]) oval_frame(2.1, 7.6, wall + 3.5, 1.05);

   // Глухая ниша под плату дисплея 1.8" и боковой вырез под 8 пинов
   translate([0, py, wall - 0.55]) cube([tft_w, tft_h, 1.3], center=true);
   translate([tft_w/2 - 3.2, py, wall - 0.95]) cube([7.5, tft_h - 4.0, 1.5], center=true);

   // Глухое утонение потолка изнутри над сенсорами тача до touch_wall = 1.25 мм
   translate([t1_x, ih + (wall - touch_wall)/2 - 0.2, touch_z])
    cube([t1_w - 0.8, (wall - touch_wall) + 0.4, t1_l - 0.8], center=true);
   translate([t2_x, ih + (wall - touch_wall)/2 - 0.2, touch_z])
    cube([t2_w - 1.0, (wall - touch_wall) + 0.4, t2_l - 1.0], center=true);

   // Мелкие контурные пазы (0.35 мм) на макушке под ушки и кнопки тач
   for(sx=[-1,1]) translate([sx*ear_x, sy - top_eng_d/2, ear_z - ear_depth/2]) hull(){
    translate([-sx*6.5, 0, 0]) cube([0.4, top_eng_d + 0.1, ear_depth + 0.4], center=true);
    translate([sx*6.5,  0, 0]) cube([0.4, top_eng_d + 0.1, ear_depth + 0.4], center=true);
   }
   translate([t1_x, sy, touch_z]) rotate([90, 0, 0]) eng_contour(t1_w, t1_l, 2.5, top_eng_d);
   translate([t2_x, sy, touch_z]) rotate([90, 0, 0]) eng_contour(t2_w, t2_l, 3.0, top_eng_d);

   // Декор мордочки, передних и задних лапок, хвоста и крестика
   translate([0, oy, 0]) eng_contour(46.5, 39.5, 6.2);
   nose_y = oy - 21.8;
   for(sx=[-1,1]) for(wy=[-2.8, 0, 2.8]) translate([sx*23.5, nose_y+wy, 0]) rotate([0,0,sx*wy*2.2]) eng_stroke(10.2);
   translate([0, nose_y, 0]) difference(){
    hull(){translate([-2.0,1.1,0])cylinder(h=eng_d*2+0.4,r=0.8,center=true);translate([2.0,1.1,0])cylinder(h=eng_d*2+0.4,r=0.8,center=true);translate([0,-1.25,0])cylinder(h=eng_d*2+0.4,r=0.8,center=true);}
    hull(){translate([-0.6,0.4,0])cylinder(h=eng_d*2+0.8,r=0.2,center=true);translate([0.6,0.4,0])cylinder(h=eng_d*2+0.8,r=0.2,center=true);translate([0,-0.35,0])cylinder(h=eng_d*2+0.8,r=0.2,center=true);}
   }
   for(sx=[-1,1]) translate([sx*2.6, nose_y-3.5, 0]) difference(){cylinder(h=eng_d*2+0.4,d=5.5,center=true);cylinder(h=eng_d*2+0.8,d=5.5-eng_w*2,center=true);translate([0,1.9,0])cube([6.2,3.8,eng_d*2+1.0],center=true);}

   // Передние лапки
   for(sx=[-1,1]){lx=sx*19.5; ly=4.8; translate([lx,ly,0]) eng_contour(18.5,9.6,4.4); for(cx=[-3.8,3.8]) translate([lx+cx,ly-2.1,0]) rotate([0,0,90-cx*2.5]) eng_stroke(3.0);}

   // Увеличенные задние лапки у самого нижнего края корпуса
   for(sx=[-1,1]) translate([sx*(ow_o/2), 9.2, od_o-23.5]) rotate([0,90,0]){
    eng_contour(26.5, 17.5, 8.2);
    translate([7.5, -4.4, 0]){
     eng_contour(22.0, 9.2, 4.2);
     for(cy=[-2.2, 0, 2.2]) translate([7.8, cy, 0]) rotate([0,0,-cy*3.5]) eng_stroke(3.6);
    }
   }

   // Опущенный и расширенный хвостик сзади и на правом боку
   L_rear = x_corn - tail_x0;
   translate([(tail_x0 + x_corn)/2, tail_y, od_o]) for(dy=[-tail_dy, tail_dy]) translate([0, dy, 0]) eng_stroke(L_rear + eng_w);
   translate([tail_x0, tail_y, od_o]) difference(){
    cylinder(h=eng_d*2+0.4, d=tail_w, center=true);
    cylinder(h=eng_d*2+0.8, d=tail_w - eng_w*2, center=true);
    translate([tail_w/2, 0, 0]) cube([tail_w, tail_w+1, eng_d*2+1.0], center=true);
   }
   translate([x_corn, tail_y, z_corn]) rotate([90,0,0]) for(dy=[-tail_dy, tail_dy]) translate([0,0,dy]) difference(){
    cylinder(h=eng_w, r=7.2, center=true);
    cylinder(h=eng_w+0.6, r=7.1-eng_d, center=true);
    translate([-10,0,0]) cube([20,20,eng_w+1.2], center=true);
    translate([0,-10,0]) cube([20,20,eng_w+1.2], center=true);
   }
   z_tip = od_o - 27.0; L_side = z_corn - z_tip;
   translate([ow_o/2, tail_y, z_corn - L_side/2]) rotate([0,90,0]){
    for(cy=[-tail_dy, tail_dy]) translate([0, cy, 0]) eng_stroke(L_side + eng_w);
    translate([L_side/2, 0, 0]) difference(){
     cylinder(h=eng_d*2+0.4, d=tail_w, center=true);
     cylinder(h=eng_d*2+0.8, d=tail_w - eng_w*2, center=true);
     translate([-tail_w/2, 0, 0]) cube([tail_w, tail_w+1, eng_d*2+1.0], center=true);
    }
    for(cy=[-2.2, 2.2]) translate([L_side/2 - 4.0, cy, 0]) eng_stroke(3.6);
   }
   // Увеличенный крестик (попка кота) ниже хвостика
   for(ang=[-45, 45]) translate([0, 23.5, od_o]) rotate([0, 0, ang]) eng_stroke(6.2);
  }

  // 1. 4 опорные шайбы и центрирующие штырьки дисплея 1.8"
  for(sx=[-1,1]) for(sy2=[-1,1]) translate([sx*tft_dx/2, py + sy2*tft_dy/2, wall - 1.2]){
   cylinder(h=3.1, d=5.0);
   translate([0,0,3.1]) cylinder(h=1.9, d=1.8);
   translate([0,0,5.0]) cylinder(h=0.5, d1=1.8, d2=1.2);
  }

  // 2. Монолитные салазки дисплея 1.8" — ВХОДОМ ВНИЗ, ПОДНЯТЫ НАД ШТЫРЬКАМИ (Z = 7.2 мм)
  sl_z_bot = (wall - 1.2) + 3.1 + 2.7; // 7.2 мм — выше кончиков штырьков (6.9 мм) на 0.3 мм
  sl_slot_h = 1.5; sl_top_w = 1.6; sl_h = sl_slot_h + sl_top_w;
  sl_len = tft_h/2 + 3.0;
  sl_yc  = py - sl_len/2 + 2.0;
  for(sx=[-1,1]) difference(){
   union(){
    translate([sx*(tft_w/2+2.3), sl_yc, sl_z_bot+sl_h/2]) cube([4.6, sl_len, sl_h], center=true);
    hull(){
     translate([sx*(tft_w/2+3.4), sl_yc, wall - 1.2]) cube([2.4, sl_len, 0.2], center=true);
     translate([sx*(tft_w/2+2.3), sl_yc, sl_z_bot]) cube([4.6, sl_len, 0.2], center=true);
    }
   }
   translate([0, sl_yc, sl_z_bot+sl_slot_h/2]) cube([tft_w+3.6, sl_len+2.0, sl_slot_h], center=true);
  }

  // 3. Два монолитных сквозных кармана под тач-кнопки на потолке (без ограничителей)
  touch_pocket(t1_x, touch_z, t1_w, t1_l, touch_slot);
  touch_pocket(t2_x, touch_z, t2_w, t2_l, touch_slot);

  // 4. Левая стенка: ВЕРТИКАЛЬНЫЕ салазки динамика 20x30 мм (подняты выше проводов DuPont!)
  sp_wall = 1.8; sp_x_in = -iw/2 + spk_t;
  for(sz=[-1,1]){
   translate([-iw/2 + (spk_t + sp_wall)/2, spk_y, spk_z + sz*(spk_l/2 + sp_wall/2)])
    cube([spk_t + sp_wall, spk_w, sp_wall], center=true);
   translate([sp_x_in + sp_wall/2, spk_y, spk_z + sz*(spk_l/2 - 0.5)])
    cube([sp_wall, spk_w, 2.2], center=true);
  }

  // 5. Левая стенка: ВЕРТИКАЛЬНЫЕ салазки платы MAX98357A (подняты выше проводов DuPont!)
  am_slot = 2.4; am_wall = 1.6;
  for(sz=[-1,1]){
   translate([-iw/2 + (am_slot + am_wall)/2, amp_y, amp_z + sz*(amp_l/2 + am_wall/2)])
    cube([am_slot + am_wall, amp_w, am_wall], center=true);
   translate([-iw/2 + am_slot + am_wall/2, amp_y, amp_z + sz*(amp_l/2 - 0.5)])
    cube([am_wall, amp_w, 2.2], center=true);
  }

  // 6. Правая стенка: Монолитная полочка под возможный аккумулятор (поднята выше проводов DuPont!)
  sh_t = 1.8; lip_h = 3.5;
  translate([iw/2 - bat_shelf_w/2, bat_shelf_y - sh_t/2, wall + id/2])
   cube([bat_shelf_w, sh_t, bat_shelf_l], center=true);
  translate([iw/2 - bat_shelf_w + sh_t/2, bat_shelf_y + lip_h/2 - sh_t, wall + id/2])
   cube([sh_t, lip_h, bat_shelf_l], center=true);
  for(sz=[-1,1]) hull(){
   translate([iw/2 - 0.2, bat_shelf_y - sh_t, wall + id/2 + sz*(bat_shelf_l/2 - 3.0)]) cube([0.4, 0.4, 1.8], center=true);
   translate([iw/2 - bat_shelf_w + 0.6, bat_shelf_y - sh_t, wall + id/2 + sz*(bat_shelf_l/2 - 3.0)]) cube([0.4, 0.4, 1.8], center=true);
   translate([iw/2 - 0.2, bat_shelf_y - 6.5, wall + id/2 + sz*(bat_shelf_l/2 - 3.0)]) cube([0.4, 0.4, 1.8], center=true);
  }
 }
}
// =========================================================================
// ЧАСТЬ 3 ИЗ 3: ГЛУХАЯ ЗАДВИЖКА (СНИЗУ), РАМКА 1.8", ДНО, НОЖКИ, МАКЕТЫ И ВЫВОД
// =========================================================================

// 11. ТОНКАЯ ГЛУХАЯ ЗАДВИЖНАЯ ПЛАСТИНА ДИСПЛЕЯ 1.8" (ПРОХОДИТ ПОВЕРХ ШТЫРЕЙ!)
module tft_retainer(){
 ret_w = tft_w + 3.2;
 ret_l = tft_h/2 + 1.8;
 ret_t = 1.1; // Тонкая глухая пластина 1.1 мм (без прорезей, зазор под поролон/бумагу)
 union(){
  translate([0, 0, ret_t/2]) cube([ret_w, ret_l, ret_t], center=true);
  // Язычок направлен ВНИЗ (к открытому дну корпуса, чтобы задвигать снизу вверх)
  translate([0, -ret_l/2 - 1.1, ret_t/2]) hull(){
   cube([13.0, 1.4, ret_t], center=true);
   translate([0, -1.0, 0]) cylinder(h=ret_t, d=5.6, center=true);
  }
 }
}

// 12. ПРЯМОУГОЛЬНАЯ НАКЛАДНАЯ РАМКА ДИСПЛЕЯ 1.8" (BEZEL — БЕЗ КАСАНИЯ СТЕКЛА!)
module bezel(){
 difference(){
  union(){
   translate([0, 0, 0.75]) oval_frame(45.2, 38.2, 1.5, 6.0);
   translate([0, 0, 1.75]) oval_frame(35.3, 28.3, 0.85, 2.1);
   for(sx=[-1,1]) translate([sx*35.3/2, 0, 1.75]) cylinder(h=0.80, d=0.75, center=true);
   for(sy=[-1,1]) translate([0, sy*28.3/2, 1.75]) cylinder(h=0.80, d=0.75, center=true);
  }
  oval_frame(33.8, 26.8, 8.0, 1.6);
 }
}

// 13. НИЖНЯЯ КРЫШКА (BASE) С МОНОЛИТНЫМ ЛОЖЕМ ПОД ПЛАТУ 51 x 66 ММ И КОЛОДЦЕМ 4.2 ММ ПОД ПАЙКУ
module base(){
 lim_h   = sh + 2.6;
 lim_t   = 1.8;
 shelf_w = 2.0;
 z_mid   = wall + id/2;
 z_plat  = wall - 0.55;
 exp_zc  = (wall + id - 0.3 - lim_t) - exp_l/2;

 difference(){
  union(){
   // 1. Основная монолитная плита крышки (толщина 3.4 мм)
   translate([0, -0.6, z_plat]) rbox(base_w, bt + 0.6, base_d, max(2.0, cr - wall/2 + 0.55));

   // 2. Пружинные лепестки-защёлки по периметру
   for(sx=[-1,1]) hull(){
    translate([sx*(iw/2 - 0.85), bt, z_mid])       cube([1.2, 1.4, 20.0], center=true);
    translate([sx*(iw/2 - 1.15), bt + 1.8, z_mid]) cube([0.6, 0.4, 18.0], center=true);
   }
   for(sz=[-1,1]) hull(){
    translate([0, bt, z_mid + sz*(id/2 - 0.85)])       cube([18.0, 1.4, 1.2], center=true);
    translate([0, bt + 1.8, z_mid + sz*(id/2 - 1.15)]) cube([16.0, 0.4, 0.6], center=true);
   }

   // 3. Фрикционные валики фиксации крышки
   for(sx=[-1,1]) translate([sx*(iw/2 - 0.22), bt + 0.9, z_mid])
    rotate([-90,0,0]) cylinder(h=1.4, d=0.42, center=true);
   for(sz=[-1,1]) translate([0, bt + 0.9, z_mid + sz*(id/2 - 0.22)])
    rotate([0,90,0]) cylinder(h=14.0, d=0.42, center=true);

   // 4. Монолитные внешние ограничители платы расширения (51.8 x 66.8 мм)
   for(sx=[-1,1]) translate([exp_x + sx*(exp_w/2 + lim_t/2), bt + lim_h/2, exp_zc])
    cube([lim_t, lim_h, exp_l + lim_t*2], center=true);

   // Задний ограничитель: вырезы начинаются строго от плоскости текстолита port_y0 (7.8 мм) вверх!
   difference(){
    translate([exp_x, bt + lim_h/2, exp_zc + exp_l/2 + lim_t/2])
     cube([exp_w + lim_t*2, lim_h, lim_t], center=true);
    translate([dc_x,   port_y0 + 5.0, exp_zc + exp_l/2 + lim_t/2]) cube([dc_w + 0.6,   10.0, lim_t + 2.0], center=true);
    translate([usb1_x, port_y0 + 5.0, exp_zc + exp_l/2 + lim_t/2]) cube([usb1_w + 0.6, 10.0, lim_t + 2.0], center=true);
    translate([usb2_x, port_y0 + 5.0, exp_zc + exp_l/2 + lim_t/2]) cube([usb2_w + 0.6, 10.0, lim_t + 2.0], center=true);
   }

   // Передние упоры платы расширения
   for(sx=[-1,1]) translate([exp_x + sx*(exp_w/2 - 7.5), bt + lim_h/2, exp_zc - exp_l/2 - lim_t/2])
    cube([15.0, lim_h, lim_t], center=true);

   // 5. Монолитные опорные полочки под края платы (центр пустой для штырьков пайки)
   for(sx=[-1,1]) translate([exp_x + sx*(exp_w/2 - shelf_w/2), bt + sh/2, exp_zc])
    cube([shelf_w, sh, exp_l], center=true);
   for(sz=[-1,1]) translate([exp_x, bt + sh/2, exp_zc + sz*(exp_l/2 - shelf_w/2)])
    cube([exp_w, sh, shelf_w], center=true);
  }

  // Глухое углубление (0.6 мм) в центре ложа (итого 3.6 + 0.6 = 4.2 мм колодец под ножки пайки!)
  translate([exp_x, bt + 0.2, exp_zc])
   cube([exp_w - shelf_w*2, 1.6, exp_l - shelf_w*2], center=true);

  // Неглубокая фаска сзади сверху для удобного поддевания крышки
  translate([0, bt + 0.2, z_plat + base_d + 0.2]) cube([14.0, 1.2, 1.2], center=true);

  // 4 глухих отверстия под ножки снизу
  for(sx=[-1,1]) for(sz=[-1,1])
   translate([sx*(base_w/2 - foot_off), -1.1, z_plat + base_d/2 + sz*(base_d/2 - foot_off)])
    rotate([-90,0,0]) cylinder(h=2.45, d=5.2);
 }
}

// 14. СЪЁМНЫЕ НОЖКИ (4 ШТ.)
module feet(){
 for(ix=[0,1]) for(iy=[0,1]) translate([ix*14, iy*14, 0]){
  cylinder(h=fh+0.2, d1=8.5, d2=7.0);
  translate([0,0,fh+0.2]) cylinder(h=1.45, d=4.9);
  for(a=[0,120,240]) rotate([0,0,a])
   translate([4.9/2, 0, fh+0.2]) cylinder(h=1.4, d=0.55);
  translate([0,0,fh+1.65]) cylinder(h=0.3, d1=4.9, d2=4.2);
 }
}

// 15. 3D-МАКЕТЫ ВСЕХ ЭЛЕКТРОННЫХ КОМПОНЕНТОВ ВНУТРИ (ДЛЯ ВИЗУАЛЬНОЙ ПРОВЕРКИ)
module electronics_mockups(){
 oy = tft_glass_y;
 py = tft_pcb_y;
 lim_t = 1.8;
 exp_zc = (wall + id - 0.3 - lim_t) - exp_l/2;

 // Дисплей TFT 1.8" (красная плата + стекло + 8 пинов сбоку)
 %color("Crimson", 0.85)    translate([0, py, wall + 1.9 + 0.8]) cube([56.0, 34.5, 1.6], center=true);
 %color("Black", 0.90)      translate([0, oy, wall - 0.3])       cube([46.5, 34.0, 1.5], center=true);
 %color("Gold", 0.90)       translate([25.5, py, wall + 4.2])    cube([2.5, 21.0, 4.0], center=true);

 // Плата расширения ESP32-WROOM-32 (51 x 66 мм) + ESP32 + USB-C, Micro-USB и квадратный чёрный DC
 %color("DimGray", 0.85)    translate([exp_x, bt + sh + 0.8, exp_zc])    cube([51.0, 1.6, 66.0], center=true);
 %color("MidnightBlue",0.8) translate([exp_x, bt + sh + 11.5, exp_zc])   cube([25.5, 1.6, 51.5], center=true);
 %color("Silver", 0.95)     translate([usb1_x, usb1_y, exp_zc + 31.0])  cube([9.0, 3.2, 7.5], center=true);
 %color("Silver", 0.95)     translate([usb2_x, usb2_y, exp_zc + 31.0])  cube([8.0, 2.8, 6.0], center=true);
 %color("Black", 0.95)      translate([dc_x,   dc_y,   exp_zc + 32.5])  cube([8.6, 10.8, 11.0], center=true);

 // Динамик 8 Ом 1 Вт (20 x 30 мм) и плата усилителя MAX98357A на левой стенке
 %color("DarkSlateGray",0.85) translate([-iw/2 + 2.2, spk_y, spk_z]) cube([4.2, 20.0, 30.0], center=true);
 %color("Purple", 0.85)       translate([-iw/2 + 1.2, amp_y, amp_z]) cube([1.6, 19.0, 18.0], center=true);

 // Два сенсора TTP223 на потолке (красный слева + крупный синий справа)
 %color("Red", 0.85)          translate([t1_x, ih - 0.8, touch_z]) cube([11.5, 1.6, 15.0], center=true);
 %color("DodgerBlue", 0.85)   translate([t2_x, ih - 0.8, touch_z]) cube([23.0, 1.6, 23.0], center=true);
}

// 16. РЕЖИМ СБОРКИ (assemble_view = true) ИЛИ РАСКЛАДКА ДЛЯ ПЕЧАТИ КРЫШЕЙ НА СТОЛ (false)
if (assemble_view) {
 %shell();
 if (show_mockups) electronics_mockups();

 // Увеличенные ушки в пазах на крыше
 for(sx=[-1,1]) translate([sx*ear_x, ih + wall - top_eng_d, ear_z - ear_depth]) ear_single(sx);

 // Нижняя крышка с 4 ножками
 base();
 z_plat = wall - 0.55;
 for(sx=[-1,1]) for(sz=[-1,1])
  translate([sx*(base_w/2 - foot_off), -(fh + 0.2) - 0.6, z_plat + base_d/2 + sz*(base_d/2 - foot_off)])
   rotate([-90,0,0]) {
    cylinder(h=fh+0.2, d1=8.5, d2=7.0);
    translate([0,0,fh+0.2]) cylinder(h=1.45, d=4.9);
   }

 // Рамка дисплея спереди
 translate([0, tft_glass_y, -1.5]) bezel();

 // Тонкая глухая задвижная пластина в салазках за дисплеем (поверх штырей!)
 sl_z_bot = (wall - 1.2) + 3.1 + 2.7;
 translate([0, tft_pcb_y - tft_h/4 + 0.4, sl_z_bot + 0.2]) tft_retainer();

} else {
 x_col2 = print_shell ? (ow_o + 16) : 0;
 x_col3 = x_col2 + 64;

 // 1. Основной корпус перевёрнут ПЛОСКОЙ КРЫШЕЙ НА СТОЛ (Z=0) — печать без поддержек!
 if(print_shell){
  translate([0, 0, ih + wall]) rotate([180, 0, 0]) shell();
  if(show_mockups) translate([0, 0, ih + wall]) rotate([180, 0, 0]) electronics_mockups();
 }
 // 2. Нижняя крышка плашмя на стол
 if(print_base)    translate([x_col3, -0.6, -(wall - 0.55)]) rotate([90,0,0]) base();
 // 3. Увеличенные съёмные ушки
 if(print_ears)    translate([x_col2, 62, 0]) ears_pair();
 // 4. Съёмные ножки 4 шт.
 if(print_feet)    translate([x_col2 - 7, 38, 0]) feet();
 // 5. Рамка дисплея 1.8"
 if(print_bezel)   translate([x_col2, 10, 0]) bezel();
 // 6. Тонкая глухая задвижная пластина дисплея 1.8"
 if(print_tft_ret) translate([x_col2, -26, 0]) tft_retainer();
}
