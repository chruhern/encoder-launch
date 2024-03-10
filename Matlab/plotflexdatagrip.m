clear all
close all
clc

data = [   
965
960
956
935
932
927
900
890
874
855
845
843
825
817
790
783
779
765
772
742
752
743
753
716
733
716
712
688
691
699
692
682
668
658
634
661
646
621
625
618
621
609
614
608
607
599
595
604
591
573
575
586
580
560
565
564
567
570
568
540
564
545
544
561
559
561
];
x = linspace(0,length(data),length(data));

p = polyfit(x,data,2);
polyFit = polyval(p,x);
figure 
plot(x,data, 'o')  
hold on
plot(x,polyFit)             

syms a b c x y
eqn = a*x^2 + b*x + c == y
S = solve(eqn, x)

syms x
eqn = p(1)*x^2 + p(2)*x + p(3) == 965
S = solve(eqn)
eval(S)

T = table(x,data,polyFit,polyFit-data,'VariableNames',{'X','Y','Fit','FitError'})
mean(polyFit-data)