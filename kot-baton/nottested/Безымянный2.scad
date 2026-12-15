// =========================================================================
// KOTOBOT / KOT-BATON V7.5 (OLED 0.96" + ESP32-C3 SUPERMINI + DUPONT + БУЗЕР)
// ЧАСТЬ 1 ИЗ 3: ПАРАМЕТРЫ, ГЕОМЕТРИЯ И УВЕЛИЧЕННЫЕ СЪЁМНЫЕ УШКИ
// =========================================================================

// 1. РЕЖИМ ПРОСМОТРА И ВЫБОР ДЕТАЛЕЙ ДЛЯ ПЕЧАТИ
assemble_view  = false; // true = собранный вид, false = раскладка на стол (крышей вниз)
show_mockups   = false; // true = показать 3D-макеты электроники внутри
print_shell    = true;  // 1. Основной корпус (печатается крышей на стол, без поддержек!)
print_base     = true;  // 2. Нижняя крышка с ложем под плату ESP32-C3 Exp (22.5x37.4 мм)
print_ears     = true;  // 3. Съёмные ушки 2 шт. (клеятся в пазы на крыше)
print_feet     = true;  // 4. Съёмные цанговые ножки 4 шт.
print_bezel    = true;  // 5. Прямоугольная рамка дисплея OLED 0.96"
print_oled_ret = true;  // 6. Тонкая глухая задвижка дисплея (вставляется СНИЗУ поверх штырей!)

// 2. ЕДИНАЯ ТОЛЩИНА ВСЕХ СТЕНОК И БЕЗОПАСНАЯ ГЛУБИНА ГРАВИРОВКИ
wall      = 2.6;  // Единая толщина ВСЕХ стенок корпуса (перед, зад, бока, крыша = 2.6 мм)
bt        = 2.8;  // Глубина посадки нижней крышки в корпус
fh        = 2.5;  // Высота ножек
cr        = 6.0;  // Радиус скругления углов корпуса

eng_w     = 1.35; // Ширина линий декоративной гравировки
eng_d     = 0.55; // Глубина гравировки на стенках 2.6 мм (остаётся 2.05 мм монолита)
top_eng_d = 0.20; // Безопасная глубина гравировки на крыше (1 слой 0.2 мм — остаётся 1.20 мм монолита!)

// 3. ВНУТРЕННИЕ И НАРУЖНЫЕ ГАБАРИТЫ КОРПУСА (С ЗАПАСОМ ПОД ПРОВОДА DUPONT)
iw = 58.0; // Внутренняя ширина
ih = 54.0; // Внутренняя высота
id = 70.0; // Внутренняя глубина
ow_o = iw + wall*2;      // 63.2 мм
oh_o = ih + bt + wall;   // 59.4 мм
od_o = id + wall*2;      // 75.2 мм

// 4. ДВА СКВОЗНЫХ КАРМАНА ТАЧ-КНОПОК НА ПОТОЛКЕ ДРУГ ЗА ДРУГОМ (БЕЗ ОГРАНИЧИТЕЛЕЙ)
touch_wall = 1.40; // Толщина глухой мембраны крыши над сенсорами (под гравировкой остаётся 1.20 мм)
touch_slot = 5.5;  // Высота паза салазок под пайку и провода DuPont (5.5 мм)

// Карман №1 (спереди): маленькая красная TTP223 (~11.5 x 15 мм)
t1_w = 12.4; t1_l = 16.0; t1_x = 0.0; t1_z = 21.0;
// Карман №2 (сзади): крупная синяя TTP223 со штырями (~23 x 23 мм)
t2_w = 24.2; t2_l = 24.2; t2_x = 0.0; t2_z = 47.0;

// 5. ПЛАТА РАСШИРЕНИЯ ESP32-C3 SUPERMINI (22.5 x 37.4 ММ) И РАЗЪЁМ USB-C СЗАДИ
exp_w = 23.3; // Ширина платы 22.5 мм + допуск
exp_l = 38.2; // Длина платы 37.4 мм + допуск
exp_x = 0.0;
sh    = 3.6;  // Высота полочек ложа (+ 0.6 мм углубление дна = 4.2 мм колодец под пайку!)

// Базовая плоскость платы расширения и высота разъёма USB-C установленной сверху ESP32-C3 SuperMini
pcb_top_y = bt + sh + 1.6;     // 8.0 мм (верх текстолита платы расширения)
usb1_x    = 0.0;               // USB-C строго по центру платы
usb1_w    = 10.6;              // Ширина окна под штекер USB-C
usb1_h    = 5.2;               // Высота окна под штекер USB-C
usb1_y    = pcb_top_y + 8.5;   // 16.5 мм (высота USB-C на плате ESP32-C3 в гребёнках)

// 6. ДИСПЛЕЙ 0.96" OLED SSD1306 128x64
oled_w       = 28.2; // Ширина платы 0.96" OLED с допуском
oled_h       = 28.6; // Высота платы 0.96" OLED с допуском
oled_dx      = 22.0; // Межосевое расстояние отверстий по ширине
oled_dy      = 23.0; // Межосевое расстояние отверстий по высоте
oled_mat_w   = 23.2; // Видимое окно экрана (ширина)
oled_mat_h   = 12.6; // Видимое окно экрана (высота)
oled_glass_y = 32.0; // Центр экрана по высоте
oled_pcb_y   = 32.0;

// 7. ПЬЕЗОБУЗЕР (Ø12 ММ) НА ЛЕВОЙ СТЕНКЕ И ПОЛОЧКА ПОД АКБ НА ПРАВОЙ
buz_d = 12.6; // Диаметр посадочного кольца под стандартный пьезобузер Ø12 мм
buz_h = 6.5;  // Глубина кольца-держателя
buz_y = 33.0;
buz_z = 36.0;

// Монолитная полочка под аккумулятор 3.7V на правой стенке
bat_shelf_y = 34.0;
bat_shelf_w = 8.5;
bat_shelf_l = 48.0;

// Координаты и габариты увеличенных съёмных ушек на крыше
ear_x     = 20.5;
ear_z     = 12.0;
ear_depth = 16.0;

base_w = iw + 1.1; base_d = id + 1.1;
foot_off = 8.5;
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
   translate([-sx*5.8, 0,    0]) cylinder(h=ear_depth, r=1.7);
   translate([sx*5.8,  0,    0]) cylinder(h=ear_depth, r=1.7);
   translate([sx*0.9,  10.5, 0]) cylinder(h=9.8,       r=2.2);
  }
  difference(){
   hull(){
    translate([-sx*3.4, 2.0, 0]) cylinder(h=eng_d*2+0.4, r=1.0, center=true);
    translate([sx*3.4,  2.0, 0]) cylinder(h=eng_d*2+0.4, r=1.0, center=true);
    translate([sx*0.5,  7.8, 0]) cylinder(h=eng_d*2+0.4, r=1.2, center=true);
   }
   hull(){
    translate([-sx*(3.4-eng_w*1.05), 2.0+eng_w*0.85, 0]) cylinder(h=eng_d*2+0.8, r=0.4, center=true);
    translate([sx*(3.4-eng_w*1.05),  2.0+eng_w*0.85, 0]) cylinder(h=eng_d*2+0.8, r=0.4, center=true);
    translate([sx*0.5, 7.8-eng_w*1.25, 0]) cylinder(h=eng_d*2+0.8, r=0.4, center=true);
   }
  }
 }
}

module ears_pair(){
 translate([-13, 0, 0]) ear_single(-1);
 translate([13,  0, 0]) ear_single(1);
}

// =========================================================================
// ЧАСТЬ 2А ИЗ 3: ОСНОВНОЙ КОРПУС (SHELL — НАЧАЛО: ОКНА И ГРАВИРОВКА)
// =========================================================================
module touch_pocket(cx, cz, pw, pl, slot_h){
 tk_wall = 1.6;
 tk_h  = slot_h + tk_wall;
 tk_w  = pw + tk_wall*2;
 difference(){
  translate([cx, ih - tk_h/2 + 0.2, cz]) cube([tk_w, tk_h + 0.4, pl], center=true);
  translate([cx, ih - slot_h/2, cz]) cube([pw, slot_h + 0.1, pl + 2.0], center=true);
  translate([cx, ih - tk_h/2 - 0.4, cz]) cube([pw - 3.6, tk_h + 1.2, pl + 2.0], center=true);
 }
}

module shell(){
 sy = ih + wall;
 oy = oled_glass_y;
 py = oled_pcb_y;

 tail_y = 33.5;
 tail_w = 11.5;
 tail_dy = tail_w/2 - eng_w/2;
 tail_x0 = -5.0;
 x_corn = ow_o/2 - 6.5;
 z_corn = od_o - 6.5;

 union(){
  difference(){
   rbox(ow_o, sy, od_o, 7.0);

   r_in = max(2.0, cr - wall/2);
   translate([0, -1.0, wall]) rbox(iw, ih + 1.0, id, r_in);

   translate([0, -0.5, wall - 0.85]) rbox(iw + 1.7, bt + 0.5, id + 1.7, r_in + 0.85);

   // 1. Окно под дисплей 0.96" OLED (128x64)
   translate([0, oy, -0.5]) hull(){
    oval_frame(oled_mat_w, oled_mat_h, 0.2, 1.8);
    translate([0, 0, wall + 0.8]) oval_frame(oled_mat_w + 2.0, oled_mat_h + 2.0, 0.2, 2.4);
   }

   // 2. Акустическая перфорация напротив пьезобузера
   for(dy=[-3.5, 0, 3.5]) for(dz=[-3.5, 0, 3.5])
    if(abs(dy) + abs(dz) <= 4.0)
     translate([-ow_o/2 + wall/2, buz_y + dy, buz_z + dz]) rotate([0,90,0]) cylinder(h=wall + 2.6, d=1.8, center=true);

   // 3. Разъём питания USB-C на задней стенке
   translate([usb1_x, usb1_y, od_o - wall/2]) oval_frame(usb1_w, usb1_h, wall + 3.5, 2.0);
   translate([usb1_x, usb1_y, od_o - 0.30])   oval_frame(usb1_w + 1.4, usb1_h + 1.4, 1.2, 2.5);

   // 4. Вентиляционные прорези строго внутри контура хвоста
   for(vx=[0.0, 5.5, 11.0, 16.5])
    translate([vx, tail_y, od_o - wall/2]) rotate([0, 0, -14]) oval_frame(1.8, 6.2, wall + 3.5, 0.9);

   // Ниша под плату дисплея 0.96" OLED и вырез под 4 верхних пина
   translate([0, py, wall - 0.55]) cube([oled_w, oled_h, 1.3], center=true);
   translate([0, py + oled_h/2 - 2.8, wall - 0.95]) cube([14.5, 6.0, 1.5], center=true);

   // Глухое утонение потолка под оба кармана тач-кнопок
   translate([t1_x, ih + (wall - touch_wall)/2, t1_z])
    cube([t1_w - 0.8, (wall - touch_wall), t1_l - 0.8], center=true);
   translate([t2_x, ih + (wall - touch_wall)/2, t2_z])
    cube([t2_w - 1.0, (wall - touch_wall), t2_l - 1.0], center=true);

   // Пазы на макушке под ушки и контуры обеих зон тач-кнопок
   for(sx=[-1,1]) translate([sx*ear_x, sy - top_eng_d/2, ear_z - ear_depth/2]) hull(){
    translate([-sx*5.9, 0, 0]) cube([0.4, top_eng_d + 0.1, ear_depth + 0.4], center=true);
    translate([sx*5.9,  0, 0]) cube([0.4, top_eng_d + 0.1, ear_depth + 0.4], center=true);
   }
   translate([t1_x, sy, t1_z]) rotate([90, 0, 0]) eng_contour(t1_w, t1_l, 2.5, top_eng_d);
   translate([t2_x, sy, t2_z]) rotate([90, 0, 0]) eng_contour(t2_w, t2_l, 3.0, top_eng_d);

   // Декор мордочки
   translate([0, oy, 0]) eng_contour(33.5, 22.5, 5.2);
   nose_y = oy - 14.0;
   for(sx=[-1,1]) for(wy=[-2.4, 0, 2.4]) translate([sx*18.5, nose_y+wy, 0]) rotate([0,0,sx*wy*2.2]) eng_stroke(8.8);
   translate([0, nose_y, 0]) difference(){
    hull(){translate([-1.8,1.0,0])cylinder(h=eng_d*2+0.4,r=0.75,center=true);translate([1.8,1.0,0])cylinder(h=eng_d*2+0.4,r=0.75,center=true);translate([0,-1.1,0])cylinder(h=eng_d*2+0.4,r=0.75,center=true);}
    hull(){translate([-0.5,0.35,0])cylinder(h=eng_d*2+0.8,r=0.2,center=true);translate([0.5,0.35,0])cylinder(h=eng_d*2+0.8,r=0.2,center=true);translate([0,-0.3,0])cylinder(h=eng_d*2+0.8,r=0.2,center=true);}
   }
   for(sx=[-1,1]) translate([sx*2.3, nose_y-3.1, 0]) difference(){cylinder(h=eng_d*2+0.4,d=4.8,center=true);cylinder(h=eng_d*2+0.8,d=4.8-eng_w*2,center=true);translate([0,1.7,0])cube([5.5,3.4,eng_d*2+1.0],center=true);}

   // Передние и задние лапки
   for(sx=[-1,1]){lx=sx*17.0; ly=4.5; translate([lx,ly,0]) eng_contour(15.5,8.2,3.8); for(cx=[-3.2,3.2]) translate([lx+cx,ly-1.8,0]) rotate([0,0,90-cx*2.5]) eng_stroke(2.6);}
   for(sx=[-1,1]) translate([sx*(ow_o/2), 8.5, od_o-21.5]) rotate([0,90,0]){
    eng_contour(22.5, 15.0, 7.0);
    translate([6.5, -3.8, 0]){
     eng_contour(18.5, 8.0, 3.6);
     for(cy=[-1.9, 0, 1.9]) translate([6.6, cy, 0]) rotate([0,0,-cy*3.5]) eng_stroke(3.0);
    }
   }

   // Хвостик и крестик
   L_rear = x_corn - tail_x0;
   translate([(tail_x0 + x_corn)/2, tail_y, od_o]) for(dy=[-tail_dy, tail_dy]) translate([0, dy, 0]) eng_stroke(L_rear + eng_w);
   translate([tail_x0, tail_y, od_o]) difference(){
    cylinder(h=eng_d*2+0.4, d=tail_w, center=true);
    cylinder(h=eng_d*2+0.8, d=tail_w - eng_w*2, center=true);
    translate([tail_w/2, 0, 0]) cube([tail_w, tail_w+1, eng_d*2+1.0], center=true);
   }
   translate([x_corn, tail_y, z_corn]) rotate([90,0,0]) for(dy=[-tail_dy, tail_dy]) translate([0,0,dy]) difference(){
    cylinder(h=eng_w, r=6.6, center=true);
    cylinder(h=eng_w+0.6, r=6.5-eng_d, center=true);
    translate([-10,0,0]) cube([20,20,eng_w+1.2], center=true);
    translate([0,-10,0]) cube([20,20,eng_w+1.2], center=true);
   }
   z_tip = od_o - 24.0; L_side = z_corn - z_tip;
   translate([ow_o/2, tail_y, z_corn - L_side/2]) rotate([0,90,0]){
    for(cy=[-tail_dy, tail_dy]) translate([0, cy, 0]) eng_stroke(L_side + eng_w);
    translate([L_side/2, 0, 0]) difference(){
     cylinder(h=eng_d*2+0.4, d=tail_w, center=true);
     cylinder(h=eng_d*2+0.8, d=tail_w - eng_w*2, center=true);
     translate([-tail_w/2, 0, 0]) cube([tail_w, tail_w+1, eng_d*2+1.0], center=true);
    }
    for(cy=[-1.9, 1.9]) translate([L_side/2 - 3.5, cy, 0]) eng_stroke(3.2);
   }
   for(ang=[-45, 45]) translate([0, 23.0, od_o]) rotate([0, 0, ang]) eng_stroke(5.4);
  }
// =========================================================================
// ЧАСТЬ 2Б ИЗ 3: ОСНОВНОЙ КОРПУС (SHELL — КОНЕЦ: САЛАЗКИ И ОБВОДКА USB-C)
// =========================================================================
  // 1. Монолитные опорные шайбы и штырьки дисплея 0.96" OLED
  for(sx=[-1,1]) for(sy2=[-1,1]) translate([sx*oled_dx/2, py + sy2*oled_dy/2, wall - 2.2]){
   cylinder(h=4.1, d=4.4);
   translate([0,0,4.1]) cylinder(h=1.9, d=1.7);
   translate([0,0,6.0]) cylinder(h=0.5, d1=1.7, d2=1.1);
  }

  // 2. Сквозные салазки прижимной задвижки дисплея 0.96" OLED
  sl_z_bot = (wall - 1.2) + 3.1 + 2.7;
  sl_slot_h = 1.5; sl_top_w = 1.6; sl_h = sl_slot_h + sl_top_w;
  sl_len = oled_h/2 + 2.5;
  sl_yc  = py - sl_len/2 + 1.8;
  for(sx=[-1,1]) difference(){
   union(){
    translate([sx*(oled_w/2+2.1), sl_yc, sl_z_bot+sl_h/2]) cube([4.2, sl_len, sl_h], center=true);
    hull(){
     translate([sx*(oled_w/2+3.1), sl_yc, wall - 2.0]) cube([2.2, sl_len, 0.2], center=true);
     translate([sx*(oled_w/2+2.1), sl_yc, sl_z_bot]) cube([4.2, sl_len, 0.2], center=true);
    }
   }
   translate([0, sl_yc, sl_z_bot+sl_slot_h/2]) cube([oled_w+3.2, sl_len+2.0, sl_slot_h], center=true);
  }

  // 3. Два универсальных сквозных кармана под тач-кнопки друг за другом
  touch_pocket(t1_x, t1_z, t1_w, t1_l, touch_slot);
  touch_pocket(t2_x, t2_z, t2_w, t2_l, touch_slot);

  // 4. Посадочное кольцо под круглый пьезобузер (Ø12 мм) со скосом 45°
  buz_wall = 1.6;
  difference(){
   union(){
    translate([-iw/2 + buz_h/2 - 0.3, buz_y, buz_z]) rotate([0,90,0])
     cylinder(h=buz_h + 0.6, d=buz_d + buz_wall*2, center=true);
    hull(){
     translate([-iw/2 + buz_h/2 - 0.3, buz_y, buz_z]) rotate([0,90,0])
      cylinder(h=buz_h + 0.6, d=buz_d + buz_wall*2, center=true);
     translate([-iw/2 - 0.3, buz_y + (buz_d/2 + buz_wall + buz_h), buz_z])
      cube([0.6, 0.4, buz_d + buz_wall*2], center=true);
    }
   }
   translate([-iw/2 + buz_h/2 + 0.2, buz_y, buz_z]) rotate([0,90,0])
    cylinder(h=buz_h + 1.2, d=buz_d, center=true);
   translate([-iw/2 + buz_h/2, buz_y - buz_d/2, buz_z])
    cube([buz_h + 2.0, 5.0, 4.5], center=true);
  }

  // 5. Полочка под аккумулятор 3.7V на правой стенке
  sh_t = 1.8; lip_h = 3.2;
  translate([iw/2 - bat_shelf_w/2 + 0.3, bat_shelf_y - sh_t/2, wall + id/2])
   cube([bat_shelf_w + 0.6, sh_t, bat_shelf_l], center=true);
  translate([iw/2 - bat_shelf_w + sh_t/2, bat_shelf_y + lip_h/2 - sh_t, wall + id/2])
   cube([sh_t, lip_h, bat_shelf_l], center=true);
  for(sz=[-1,1]) hull(){
   translate([iw/2 + 0.3, bat_shelf_y - sh_t, wall + id/2 + sz*(bat_shelf_l/2 - 3.0)]) cube([0.6, 0.4, 1.8], center=true);
   translate([iw/2 - bat_shelf_w + 0.6, bat_shelf_y - sh_t, wall + id/2 + sz*(bat_shelf_l/2 - 3.0)]) cube([0.4, 0.4, 1.8], center=true);
   translate([iw/2 + 0.3, bat_shelf_y - 6.0, wall + id/2 + sz*(bat_shelf_l/2 - 3.0)]) cube([0.6, 0.4, 1.8], center=true);
  }

  // 6. Внутренняя П-образная обводка вокруг USB-C (без упора в текстолит)
  u_col_depth = 3.2;
  u_col_wall  = 1.6;
  u_in_w      = 9.6;
  u_in_h      = 3.8;
  z_rear_in   = wall + id;
  difference(){
   union(){
    translate([usb1_x, usb1_y, z_rear_in - u_col_depth/2 + 0.3])
     oval_frame(u_in_w + u_col_wall*2, u_in_h + u_col_wall*2, u_col_depth + 0.6, 2.6);
    hull(){
     translate([usb1_x, usb1_y + u_in_h/2 + u_col_wall/2, z_rear_in - u_col_depth/2 + 0.3])
      cube([u_in_w + u_col_wall, u_col_wall, u_col_depth + 0.6], center=true);
     translate([usb1_x, usb1_y + u_in_h/2 + u_col_wall + u_col_depth, z_rear_in + 0.3])
      cube([u_in_w, 0.4, 0.6], center=true);
    }
   }
   translate([usb1_x, usb1_y, z_rear_in - u_col_depth/2])
    oval_frame(u_in_w, u_in_h, u_col_depth + 2.0, 1.6);
   translate([usb1_x, usb1_y - u_in_h, z_rear_in - u_col_depth/2])
    cube([u_in_w, u_in_h*2, u_col_depth + 2.0], center=true);
  }
 }
}
// =========================================================================
// ЧАСТЬ 3 ИЗ 3: ЗАДВИЖКА, РАМКА 0.96", ДНО, НОЖКИ, МАКЕТЫ И ВЫВОД
// =========================================================================

// 11. ТОНКАЯ ГЛУХАЯ ЗАДВИЖНАЯ ПЛАСТИНА ДИСПЛЕЯ 0.96" OLED
module oled_retainer(){
 ret_w = oled_w + 2.8;
 ret_l = oled_h/2 + 1.5;
 ret_t = 1.1;
 union(){
  translate([0, 0, ret_t/2]) cube([ret_w, ret_l, ret_t], center=true);
  translate([0, -ret_l/2 - 1.0, ret_t/2]) hull(){
   cube([10.0, 1.2, ret_t], center=true);
   translate([0, -0.9, 0]) cylinder(h=ret_t, d=4.8, center=true);
  }
 }
}

// 12. ПРЯМОУГОЛЬНАЯ НАКЛАДНАЯ РАМКА ДИСПЛЕЯ 0.96" OLED (BEZEL)
module bezel(){
 difference(){
  union(){
   translate([0, 0, 0.75]) oval_frame(32.2, 21.2, 1.5, 4.8);
   translate([0, 0, 1.75]) oval_frame(22.9, 12.3, 0.85, 1.7);
   for(sx=[-1,1]) translate([sx*22.9/2, 0, 1.75]) cylinder(h=0.80, d=0.70, center=true);
   for(sy=[-1,1]) translate([0, sy*12.3/2, 1.75]) cylinder(h=0.80, d=0.70, center=true);
  }
  oval_frame(21.4, 10.8, 8.0, 1.3);
 }
}

// 13. НИЖНЯЯ КРЫШКА (BASE) С ЛОЖЕМ ПОД ПЛАТУ ESP32-C3 EXP (22.5 x 37.4 ММ) БЕЗ ПЕРЕДНИХ ОГРАНИЧИТЕЛЕЙ
module base(){
 lim_h   = sh + 2.6;
 lim_t   = 1.8;
 shelf_w = 1.8;
 z_mid   = wall + id/2;
 z_plat  = wall - 0.55;
 exp_zc  = (wall + id - 0.3 - lim_t) - exp_l/2;

 difference(){
  union(){
   // 1. Основная монолитная плита крышки
   translate([0, -0.6, z_plat]) rbox(base_w, bt + 0.6, base_d, max(2.0, cr - wall/2 + 0.55));

   // 2. Пружинные лепестки-защёлки по периметру
   for(sx=[-1,1]) hull(){
    translate([sx*(iw/2 - 0.85), bt, z_mid])       cube([1.2, 1.4, 18.0], center=true);
    translate([sx*(iw/2 - 1.15), bt + 1.8, z_mid]) cube([0.6, 0.4, 16.0], center=true);
   }
   for(sz=[-1,1]) hull(){
    translate([0, bt, z_mid + sz*(id/2 - 0.85)])       cube([16.0, 1.4, 1.2], center=true);
    translate([0, bt + 1.8, z_mid + sz*(id/2 - 1.15)]) cube([14.0, 0.4, 0.6], center=true);
   }

   // 3. Фрикционные валики фиксации крышки
   for(sx=[-1,1]) translate([sx*(iw/2 - 0.22), bt + 0.9, z_mid])
    rotate([-90,0,0]) cylinder(h=1.4, d=0.42, center=true);
   for(sz=[-1,1]) translate([0, bt + 0.9, z_mid + sz*(id/2 - 0.22)])
    rotate([0,90,0]) cylinder(h=12.0, d=0.42, center=true);

   // 4. Боковые направляющие-салазки платы расширения (без переднего ограничителя!)
   for(sx=[-1,1]) translate([exp_x + sx*(exp_w/2 + lim_t/2), bt + lim_h/2, exp_zc])
    cube([lim_t, lim_h, exp_l + lim_t], center=true);

   // Задний упор платы (прижимает плату к задней стенке для жёсткого втыкания USB-C)
   translate([exp_x, bt + lim_h/2, exp_zc + exp_l/2 + lim_t/2])
    cube([exp_w + lim_t*2, lim_h, lim_t], center=true);

   // 5. Монолитные опорные полочки под края платы расширения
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

// 14. СЪЁМНЫЕ ЦАНГОВЫЕ НОЖКИ (4 ШТ.)
module foot_single(){
 difference(){
  union(){
   cylinder(h=fh+0.2, d1=8.5, d2=7.0);
   translate([0,0,fh+0.2]) cylinder(h=1.45, d=4.9);
   for(a=[0,120,240]) rotate([0,0,a])
    translate([4.9/2, 0, fh+0.2]) cylinder(h=1.4, d=0.35);
   translate([0,0,fh+1.65]) cylinder(h=0.3, d1=4.9, d2=4.2);
  }
  translate([0, 0, fh + 1.2]) cube([6.0, 0.7, 1.8], center=true);
  translate([0, 0, fh + 1.2]) cube([0.7, 6.0, 1.8], center=true);
 }
}

module feet(){
 for(ix=[0,1]) for(iy=[0,1]) translate([ix*14, iy*14, 0]) foot_single();
}

// 15. 3D-МАКЕТЫ ЭЛЕКТРОНИКИ И ГАБАРИТОВ РАЗЪЁМОВ DUPONT ВНУТРИ
module electronics_mockups(){
 oy = oled_glass_y;
 py = oled_pcb_y;
 lim_t = 1.8;
 exp_zc = (wall + id - 0.3 - lim_t) - exp_l/2;

 // OLED 0.96" + зона разъёма DuPont сверху
 %color("MidnightBlue", 0.85) translate([0, py, wall + 1.9 + 0.8]) cube([27.5, 28.0, 1.6], center=true);
 %color("Black", 0.90)        translate([0, oy, wall - 0.3])       cube([25.0, 16.0, 1.5], center=true);
 %color("Orange", 0.65)       translate([0, py + 11.5, wall + 9.0]) cube([13.0, 4.0, 14.0], center=true);

 // Плата расширения 22.5x37.4 + ESP32-C3 SuperMini сверху + USB-C + зона DuPont
 %color("DimGray", 0.85)      translate([exp_x, bt + sh + 0.8, exp_zc])     cube([22.5, 1.6, 37.4], center=true);
 %color("Purple", 0.85)       translate([exp_x, bt + sh + 7.5, exp_zc + 7.0]) cube([18.0, 1.6, 22.5], center=true);
 %color("Silver", 0.95)       translate([usb1_x, usb1_y, exp_zc + 17.5])   cube([9.0, 3.2, 7.5], center=true);
 %color("Orange", 0.65)       translate([exp_x, bt + sh + 16.0, exp_zc])    cube([20.0, 14.0, 32.0], center=true);

 // Пьезобузер Ø12 мм
 %color("Black", 0.90)        translate([-iw/2 + 3.0, buz_y, buz_z]) rotate([0,90,0]) cylinder(h=6.0, d=12.0, center=true);

 // Две тач-кнопки на потолке
 %color("Red", 0.85)          translate([t1_x, ih - 0.8, t1_z]) cube([11.5, 1.6, 15.0], center=true);
 %color("DodgerBlue", 0.85)   translate([t2_x, ih - 0.8, t2_z]) cube([23.0, 1.6, 23.0], center=true);
}

// 16. РЕЖИМ СБОРКИ (assemble_view = true) ИЛИ РАСКЛАДКА ДЛЯ ПЕЧАТИ КРЫШЕЙ НА СТОЛ (false)
if (assemble_view) {
 %shell();
 if (show_mockups) electronics_mockups();

 for(sx=[-1,1]) translate([sx*ear_x, ih + wall - top_eng_d, ear_z - ear_depth]) ear_single(sx);

 base();
 z_plat = wall - 0.55;
 for(sx=[-1,1]) for(sz=[-1,1])
  translate([sx*(base_w/2 - foot_off), -(fh + 0.2) - 0.6, z_plat + base_d/2 + sz*(base_d/2 - foot_off)])
   rotate([-90,0,0]) foot_single();

 translate([0, oled_glass_y, -1.5]) bezel();

 sl_z_bot = (wall - 1.2) + 3.1 + 2.7;
 translate([0, oled_pcb_y - oled_h/4 + 0.4, sl_z_bot + 0.2]) oled_retainer();

} else {
 x_col2 = print_shell ? (ow_o + 16) : 0;
 x_col3 = x_col2 + 70;

 if(print_shell){
  translate([0, 0, ih + wall]) rotate([180, 0, 0]) shell();
  if(show_mockups) translate([0, 0, ih + wall]) rotate([180, 0, 0]) electronics_mockups();
 }
 if(print_base)     translate([x_col3, 12, -(wall - 0.55)]) rotate([90,0,0]) base();
 if(print_ears)     translate([x_col2, 58, 0]) ears_pair();
 if(print_feet)     translate([x_col2 - 7, 36, 0]) feet();
 if(print_bezel)    translate([x_col2, 8, 0]) bezel();
 if(print_oled_ret) translate([x_col2, -18, 0]) oled_retainer();
}
