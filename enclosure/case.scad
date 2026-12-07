/* [Rendering options] */
// Show placeholder PCB in OpenSCAD preview
show_pcb = false;
// Lid mounting method
lid_model = "cap"; // [cap, inner-fit]
// Conditional rendering
render = "case"; // [all, case, lid]


/* [Dimensions] */
// Height of the PCB mounting stand-offs between the bottom of the case and the PCB
standoff_height = 5;
// PCB thickness
pcb_thickness = 1.6;
// Bottom layer thickness
floor_height = 1.2;
// Case wall thickness
wall_thickness = 1.2;
// Space between the top of the PCB and the top of the case
headroom = 22.0;

/* [M3 screws] */
// Outer diameter for the insert
insert_M3_diameter = 3.77;
// Depth of the insert
insert_M3_depth = 4.5;

/* [Hidden] */
$fa=$preview ? 10 : 4;
$fs=0.2;
inner_height = floor_height + standoff_height + pcb_thickness + headroom;

module wall (thickness, height) {
    linear_extrude(height, convexity=10) {
        difference() {
            offset(r=thickness)
                children();
            children();
        }
    }
}

module bottom(thickness, height) {
    linear_extrude(height, convexity=3) {
        offset(r=thickness)
            children();
    }
}

module lid(thickness, height, edge) {
    linear_extrude(height, convexity=10) {
        offset(r=thickness)
            children();
    }
    translate([0,0,-edge])
    difference() {
        linear_extrude(edge, convexity=10) {
                offset(r=-0.2)
                children();
        }
        translate([0,0, -0.5])
         linear_extrude(edge+1, convexity=10) {
                offset(r=-1.2)
                children();
        }
    }
}


module box(wall_thick, bottom_layers, height) {
    if (render == "all" || render == "case") {
        translate([0,0, bottom_layers])
            wall(wall_thick, height) children();
        bottom(wall_thick, bottom_layers) children();
    }
    
    if (render == "all" || render == "lid") {
        translate([0, 0, height+bottom_layers+0.1])
        lid(wall_thick, bottom_layers, lid_model == "inner-fit" ? headroom-2.5: bottom_layers) 
            children();
    }
}

module mount(drill, space, height) {
    translate([0,0,height/2])
        difference() {
            cylinder(h=height, r=(space/2), center=true);
            cylinder(h=(height*2), r=(drill/2), center=true);
            
            translate([0, 0, height/2+0.01])
                children();
        }
        
}

module connector(min_x, min_y, max_x, max_y, height) {
    size_x = max_x - min_x;
    size_y = max_y - min_y;
    translate([(min_x + max_x)/2, (min_y + max_y)/2, height/2])
        cube([size_x, size_y, height], center=true);
}

module pcb() {
    thickness = 1.6;

    color("#009900")
    difference() {
        linear_extrude(thickness) {
            polygon(points = [[90.500001,55.000001], [90.279037,112.999998], [90.3344536459,113.7039377949], [90.4992846166,114.39057601], [90.7695030111,115.04297006220001], [91.1384489922,115.6450553442], [91.5970327821,116.181982219], [92.1340046558,116.6406110078], [92.7360449389,117.0095569889], [93.38843899109999,117.27977538340001], [94.07507720619999,117.4446063541], [94.7790399978,117.5], [214.6,117.5], [215.303935,117.444605], [215.99059,117.27977], [216.642955,117.009545], [217.245055,116.64059], [217.781995,116.181995], [218.24059,115.645055], [218.609545,115.042955], [218.87977,114.39059], [219.044605,113.703935], [219.1,113.0], [219.1,55], [219.044605,54.296065], [218.87977,53.60941], [218.609545,52.957045], [218.24059,52.354945], [217.781995,51.818005], [217.245055,51.35941], [216.642955,50.990455], [215.99059,50.72023], [215.303935,50.555395], [214.6,50.5], [95.000001,50.500001], [94.296065,50.555395], [93.60941,50.72023], [92.957045,50.990455], [92.354945,51.35941], [91.818005,51.818005], [91.35941,52.354945], [90.990455,52.957045], [90.72023,53.60941], [90.555395,54.296065], [90.5,55.0]]);
        }
    translate([94.697056, 112.999998, -1])
        cylinder(thickness+2, 1.5999999999999943, 1.5999999999999943);
    translate([214.6, 113, -1])
        cylinder(thickness+2, 1.5999999999999943, 1.5999999999999943);
    translate([214.6, 55, -1])
        cylinder(thickness+2, 1.6000000000000014, 1.6000000000000014);
    translate([95, 55.06802, -1])
        cylinder(thickness+2, 1.6000000000000014, 1.6000000000000014);
    }
}

module case_outline() {
    polygon(points = [[88.490712,53.120712], [88.445691,115.430209], [88.49449,116.05606], [88.64061,116.66654], [88.88045,117.24665999999999], [89.20805,117.7821], [89.61541,118.2597], [90.09249,118.66766], [90.62753,118.99602], [91.20733,119.23657999999999], [91.81761,119.3835], [92.44341,119.4331], [92.443392,119.433098], [217.7307115593,119.4557898777], [218.3413130858,119.309509512], [218.9215145363,119.0694689119], [219.4570358751,118.7415880922], [219.934597069,118.3339470731], [220.3425180888,117.8565858797], [220.6707189093,117.3212645414], [220.91107951019998,116.7412230913], [221.0577198768,116.1306615649], [221.107,115.5047], [221.107,115.504704], [221.04624,52.42905], [220.86576,51.75557], [220.57112,51.12365], [220.17116,50.55249], [219.67816,50.05949], [219.107,49.65953], [218.47508,49.364889999999995], [217.8016,49.18441], [217.107,49.12365], [217.107002,49.123649], [91.7964465286,49.1843103036], [91.1232431626,49.364591204999996], [90.4915600042,49.6590326772], [89.9205571492,50.058594675], [89.4275546842,50.5512371382], [89.0275926844,51.1219199916], [88.73271121,51.753403149], [88.551910306,52.4264865144], [88.49070999999999,53.1207299856]]);
}

module Insert_M3() {
    translate([0, 0, -insert_M3_depth])
        cylinder(insert_M3_depth, insert_M3_diameter/2, insert_M3_diameter/2);
    translate([0, 0, -0.3])
        cylinder(0.3, insert_M3_diameter/2, insert_M3_diameter/2+0.3);
}

rotate([render == "lid" ? 180 : 0, 0, 0])
scale([1, -1, 1])
translate([-154.7763455, -84.28971943885, 0]) {
    pcb_top = floor_height + standoff_height + pcb_thickness;

    difference() {
        box(wall_thickness, floor_height, inner_height) {
            case_outline();
        }

    // CN1  
    translate([105.65, 112.07, pcb_top])
    rotate([0, 0, 0])
        #connector(-5.588,-5.334,5.842,8.89,9.2);

    // CN2  
    translate([185.44, 103.63, pcb_top])
    rotate([0, 0, 0])
        #connector(-8.636,-9.144,10.668,18.034,18.2);

    // CN3  
    translate([188.06, 65, pcb_top])
    rotate([0, 0, -180])
        #connector(-8.636,-9.144,10.668,18.034,18.2);

    // CN4  
    translate([204.79, 94.84, pcb_top])
    rotate([0, 0, -90])
        #connector(-8.636,-9.144,10.668,18.034,18.2);

    // CN5  
    translate([204.57, 77.04, pcb_top])
    rotate([0, 0, -90])
        #connector(-8.636,-9.144,10.668,18.034,18.2);

    // Card1  
    translate([148.8, 106.4, pcb_top])
    rotate([0, 0, 0])
        #connector(-9.652,-7.366,9.652,14.732,9.2);

    // J1  3A 1 Horizontal attachment 16P Female -25℃~+85℃ Type-C SMD USB Connectors ROHS
    translate([96.1, 68, pcb_top])
    rotate([0, 0, 90])
        #connector(-6.35,-3.556,6.35,9.398,8.2);

    // OLED1  
    translate([155.19, 62.7, pcb_top])
    rotate([0, 0, 0])
        #connector(-19.05,-3.302,19.05,33.02,25.2);

    // SW1  
    translate([167.3, 109.7, pcb_top])
    rotate([0, 0, 0])
        #connector(-9.144,-6.858,7.62,16.256,9.2);
        
    // Lid engraving
    text_depth = 0.6;   // lid is 1.2 mm thick, so stay below that
    if (render == "all" || render == "lid")
    translate([190, 55, inner_height + 2*floor_height + 0.1 - text_depth])
    rotate([0, 0, 180])
    scale([1, -1, 1])   // cancels the Y flip applied to the whole model
        linear_extrude(text_depth + 0.01)
            text("BAT/LOAD", size=4, halign="center", valign="center");
    
    translate([190, 115, inner_height + 2*floor_height + 0.1 - text_depth])
    rotate([0, 0, 0])
    scale([1, -1, 1])  
        linear_extrude(text_depth + 0.01)
            text("ALFA IN", size=4, halign="center", valign="center");
    
    translate([215, 95, inner_height + 2*floor_height + 0.1 - text_depth])
    rotate([0, 0, -90])
    scale([1, -1, 1])  
        linear_extrude(text_depth + 0.01)
            text("T1", size=4, halign="center", valign="center");
    
    translate([215, 75, inner_height + 2*floor_height + 0.1 - text_depth])
    rotate([0, 0, -90])
    scale([1, -1, 1])  
        linear_extrude(text_depth + 0.01)
            text("T2", size=4, halign="center", valign="center");
    

    }

    if (show_pcb && $preview) {
        translate([0, 0, floor_height + standoff_height])
            pcb();
    }

    if (render == "all" || render == "case") {
        // MH3 [('M3', 3)]
        translate([94.697056, 112.999998, floor_height])
        mount(3.2, 6.9, standoff_height)
            Insert_M3();
        // MH4 [('M3', 3)]
        translate([214.6, 113, floor_height])
        mount(3.2, 6.9, standoff_height)
            Insert_M3();
        // MH2 [('M3', 3)]
        translate([214.6, 55, floor_height])
        mount(3.2, 6.9, standoff_height)
            Insert_M3();
        // MH1 [('M3', 3)]
        translate([95, 55.06802, floor_height])
        mount(3.2, 6.9, standoff_height)
            Insert_M3();
    }
}
