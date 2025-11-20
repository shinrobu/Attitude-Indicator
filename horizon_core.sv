module horizon_core (
   input  logic clk, reset,
   // frame counter
   input  logic [10:0] x, y,
   // video slot interface
   input  logic cs,      
   input  logic write,  
   input  logic [13:0] addr,    
   input  logic [31:0] wr_data,
   // stream interface
   input  logic [11:0] si_rgb,
   output logic [11:0] so_rgb
);

   // delaration
   logic wr_en;
   logic bypass_reg;
   logic [9:0] intercept;
   logic [11:0] slope64; // this is divided by 64 before being plotted
   logic negative; // 1 if slope is negative, 0 otherwise
   
   logic [22:0] multipliedSlope;
   logic [15:0] middle;
   
   logic [11:0] BLUE = 12'h0AF;
   logic [11:0] ORANGE = 12'hFA0;
   logic [11:0] WHITE = 12'hFFF;

   // register
   always_ff @(posedge clk, posedge reset)
      if (reset) begin
         bypass_reg <= 1;
         intercept <= 240;
         slope64 <= 0;
      end
      else if (wr_en) begin
         if (addr[1:0] == 2'b00)
            bypass_reg <= wr_data[0];
         if (addr[1:0] == 2'b01)
            intercept <= wr_data[9:0];
         if (addr[1:0] == 2'b10)
            slope64 <= wr_data[11:0];
         if (addr[1:0] == 2'b11)
            negative <= wr_data[0];
      end

   // decoding
   assign wr_en = write & cs;
   assign multipliedSlope = (x - 320) * slope64;
   assign middle = negative ? (intercept - multipliedSlope[22:6]) : (intercept + multipliedSlope[22:6]);

   assign so_rgb = 
        bypass_reg || (si_rgb != 12'h008 && si_rgb != 12'h020) ? si_rgb :
        (y == middle) ? WHITE :
        (middle < 10000) & (y <= middle) ? BLUE : ORANGE;
endmodule
