function stats = g4plot(path, pngFile)
% G4PLOT  Inspect ADC, DMA8 or PID CSV data. MATLAB R2016a or later.
%   stats = g4plot('capture.csv', 'trace.png')
%   g4plot() plots a synthetic example. No toolbox required.
if nargin < 1
    path = fullfile(fileparts(mfilename('fullpath')), 'synthetic.csv');
end
fid = fopen(path, 'rt');
assert(fid >= 0, 'Cannot open CSV');
cleaner = onCleanup(@() fclose(fid));
names = strsplit(strtrim(fgetl(fid)), ',');
cols = numel(names);
if isequal(names, {'segment','elapsed_ms','ms','raw','mv'})
    use = 5; timeCol = 3;
elseif isequal(names, {'ms','raw','mv'})
    use = 3; timeCol = 1;
elseif isequal(names, {'ms','target','speed','drive'}) || ...
        isequal(names, {'ms','Target','Speed','Drive'})
    use = 2:4; timeCol = 1;
elseif isequal(lower(strjoin(names,',')), 'ms,pa0,pa1,pb0,pb1,pc0,pc1,pc2,pc3')
    use = 2:9; timeCol = 1;
else
    error('Unrecognized header');
end
d = textscan(fid, repmat('%f',1,cols), 'Delimiter', ',', 'CollectOutput', 1);
d = d{1};
assert(~isempty(d) && all(isfinite(d(:))), 'Empty or incomplete CSV');
delta = mod(diff(d(:,timeCol)), 2^32);
assert(all(delta < 2^31), 'Clock reset detected. Plot one segment at a time.');
t = [0; cumsum(delta)];
y = d(:,use);
stats = struct('channels',{names(use)}, 'n',size(y,1), 'min',min(y,[],1), ...
    'max',max(y,[],1), 'mean',mean(y,1), 'sd',std(y,1,1));
if nargin >= 2
    assert(~exist(pngFile,'file'), 'Choose a new PNG file name');
    fig = figure('Visible','off');
    autoClose = onCleanup(@() close(fig));
else
    fig = figure;
end
set(fig,'Color','w','Position',[70 80 1060 490]);
palette = [0 94 163; 212 81 0; 0 134 97; 131 69 168; 177 114 0; ...
           18 155 198; 184 28 68; 55 60 76] / 255;
set(gca,'ColorOrder',palette,'NextPlot','replacechildren');
plot(t,y,'LineWidth',1.6);
grid on; box off;
set(gca,'FontSize',12,'LineWidth',1);
xlabel('Time (ms)');
if cols == 4
    ylabel('Relative units');
else
    ylabel('Voltage (mV)');
end
[~,label] = fileparts(path);
title(label,'Interpreter','none','FontWeight','normal');
legend(names(use),'Location','eastoutside','Interpreter','none');
if nargin >= 2
    print(fig,pngFile,'-dpng','-r130');
end
end
