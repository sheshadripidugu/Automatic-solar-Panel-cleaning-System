# Automatic-solar-Panel-cleaning-System
hey guys!, This is my first indegeniously developed application oriented project, mainly focusing on the solar panel Irradiance issue due to Dust accumulation on the panel. SO i decided to develop an device that monitors the solar panels ouput voltage continuosly and whenever panel volatge decreases morthan avg threshold voltage/wattage limit cleaning takes place, this device consists of Arduino Uno R3,solar panel,Dc motor 30 rpm, L298N Motor Driver,  Limit Switches 2, INA219 current/voltage sensor,Rain detection sensor , microfibre Brush,and a LDR. every component used i this deviuce making as its unique role.\
Now lets see How it works

The controller monitors the panels readings continuosly, whenever the panels volatge/current reduced more than its avg, then controller gets a trigger signal to initiate the cleaning process, but our controller do not cleaning immediately it will check the three few conditions.
1. Does panels volatge really decreased as per threshold say (2.5w ) for my device
2.  Whether any rain detected
3. Does LDR reading ir Dark/Bright to confirm that reason behind panels decreased readings whether its due to clouds or Really dust accumulated on the panel.

If the above conditions satisfied then only the controller initialize the cleaning process, incase all conditions satisfied then cleaning initialzed, after one cycle it will wait for 10sec and checks the panel readings for 5 events , if still the reading below the threshold cleaninig continues otherwise it stops cleaning and enters into monitoring mode again. and this loop is Continuos...!
