clear all
close all
clc

data = [980, 860, 730, 640, 560]
x = [0,1,2,3,4];

p = polyfit(x,data,2);
polyFit = polyval(p,x);
figure 
plot(x,data, 'o')  
hold on
plot(x,polyFit)           

g = polyfit(x,data,3);
polyFit2 = polyval(g,x);
plot(x,polyFit2)

T = table(x,data,polyFit,polyFit-data,'VariableNames',{'X','Y','Fit','FitError'})
mean(polyFit-data)
T = table(x,data,polyFit2,polyFit2-data,'VariableNames',{'X','Y','Fit','FitError'})
mean(polyFit2-data)